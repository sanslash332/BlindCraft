// BlindCraft - context-aware, language-cascaded key mapping.
// SPDX-License-Identifier: MIT
//
// Maps logical action identifiers (e.g. "map.north", "classic.build_menu",
// "layer.actions", "act.attack", "build.Terran_Barracks", "train.Terran_Marine")
// to KeyCombos, organized by named contexts (INI sections such as [rts],
// [classic], [classic.navigate], [classic.select], [quick.triggers],
// [quick.actions], [quick.produce], [quick.build], [quick.build_advanced]).
//
// Design rationale:
//   - Portable in src/core/ (no Windows or BWAPI dependencies) so it can be
//     fully unit-tested on any OS and later reused when migrating the rest of
//     BlindCraft's Sound RTS and Classic keybindings.
//   - Allows multiple actionIds to share the same KeyCombo within a context:
//     essential in StarCraft where one letter (e.g. 'B' in [quick.build]) maps
//     to different race-specific buildings (Barracks / Gateway / Spawning Pool)
//     and runtime selection disambiguates which order is actually available.
//   - Supports a 4-level cascade:
//       1. Built-in code defaults (loadDefaults)
//       2. English fallback preset (keymaps/en.keys)
//       3. Active language preset (keymaps/<langCode>.keys)
//       4. User personal overrides (keys.ini)
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "KeyCombo.h"

namespace bc {

// Identifies which quick-command sublayer is active (or None during normal play).
// Mirrors StarCraft's command card split so basic and advanced buildings never
// collide on hotkeys.
enum class QuickLayer : uint8_t {
  None = 0,
  Actions,
  Produce,
  Build,
  BuildAdvanced,
};

// Returns the INI section/context name for a quick layer, or "" for None.
const char* quickLayerContext(QuickLayer layer);

// Maps a trigger actionId in [quick.triggers] (case-insensitive) to its layer.
// Returns QuickLayer::None for unknown identifiers.
QuickLayer quickLayerFromTriggerId(const std::string& actionId);

// Stores bidirectional bindings between logical action IDs and KeyCombos,
// grouped by context name. Context and action names are normalized to lowercase
// internally so user edits in keys.ini are resilient to casing differences.
class KeyMap {
 public:
  using AltKeyMasks = std::array<uint8_t, 256>;
  using ActionKeys = std::set<std::pair<std::string, std::string>>;
  struct DisplacedKey {
    std::string context, action;
    bool swapped = false;
  };
  struct FileSnapshot {
    enum class Status { Missing, Read, Error };
    Status status = Status::Error;
    std::string text;
  };

  // Removes all loaded contexts and bindings.
  void clear();

  // Populates the complete built-in defaults for all contexts ([rts],
  // [classic], [classic.navigate], [classic.select], [quick.triggers], and
  // the four StarCraft: Brood War quick-command layers) so the game remains
  // fully playable even if keymaps/ is absent.
  void loadDefaults();

  // Replaces the entire binding with one key (including any previous aliases).
  void bind(const std::string& context, const std::string& actionId, const KeyCombo& combo);

  // Replaces or removes one specific key, preserving the order and other keys.
  // With no old key, add the new key; with no new key, remove the old one.
  void replaceKey(const std::string& context, const std::string& actionId,
                  std::optional<KeyCombo> oldKey, std::optional<KeyCombo> newKey);
  std::vector<DisplacedKey> rebind(const std::string& context, const std::string& action,
                                   std::optional<KeyCombo> oldKey, const KeyCombo& newKey);
  // All-or-nothing: reject incomplete/conflicting remaps instead of losing
  // part of a legacy swap or overriding a user's explicitly assigned action.
  bool migrateLegacyRts(const std::string& text, const KeyMap& base, const ActionKeys& personal);

  // Removes all keys for `actionId` in `context`.
  void unbind(const std::string& context, const std::string& actionId);

  // Parses INI keymap text (`[context]` + `actionId = KeyCombo, KeyCombo`).
  // Each directive replaces the whole list, in order, ignoring duplicate keys.
  // Lines with value "none" or empty unbind the action; malformed combos are
  // rejected as a whole. Returns the number of valid directives applied.
  size_t parse(const std::string& text, ActionKeys* specified = nullptr);

  // Loads and applies a UTF-8 keymap file on top of current bindings.
  // Returns false if the file cannot be read or exceeds safety size limits.
  bool loadFile(const std::string& path);

  // Executes the full cascade:
  //   defaults (+ `extraDefaults`, e.g. the Sound RTS keys the game knows)
  //   -> keymaps/en.keys -> keymaps/<langCode>.keys -> userKeysPath.
  // Missing files in the cascade are silently skipped.
  void loadCascade(const std::string& keymapsDir, const std::string& langCode,
                   const std::string& userKeysPath, const KeyMap* extraDefaults = nullptr);

  // Every binding of `other`, on top of this one's.
  void merge(const KeyMap& other);

  // The action IDs bound in `context`, sorted.
  std::vector<std::string> actions(const std::string& context) const;

  // What this map changes from `base`, as keymap text: each changed action
  // with its key, "none" for one this map leaves without a key. This is what
  // the Key bindings menu writes to the player's file.
  std::string overridesText(const KeyMap& base, const ActionKeys& keep = {}) const;

  // The player's own keys file for one language: keys/<code>.ini under
  // `keysDir`; "" for an unsafe code.
  static std::string userKeysFile(const std::string& keysDir, const std::string& langCode);

  // Writes `text` to `path` through a temporary file, so a crash never
  // leaves half a file. Makes the folder if need be.
  static bool writeFile(const std::string& path, const std::string& text);
  static FileSnapshot readFile(const std::string& path);
  // Replaces only the file we loaded (or creates an absent file). Advances the
  // snapshot on success so callers can continue editing without rereading.
  static bool savePersonalFile(const std::string& path, FileSnapshot& loaded, const std::string& text);

  // The comment block at the top of a player's keys file.
  static std::string userFileHeader(const std::string& languageName);

  // All normalized action IDs bound to `combo` in `context`, oldest first.
  // Fixed contexts can prefer the last assignment; quick layers use unit availability.
  std::vector<std::string> actionsFor(const std::string& context, const KeyCombo& combo) const;

  // Returns the first (primary) KeyCombo bound to the action, if any.
  std::optional<KeyCombo> keyFor(const std::string& context, const std::string& actionId) const;

  // Returns all KeyCombos bound to the action, in their configured order.
  std::vector<KeyCombo> keysFor(const std::string& context, const std::string& actionId) const;

  // Returns every bound (context, actionId) pair currently stored in this KeyMap.
  // Useful for balance diagnostics and auditing keymap completeness.
  std::set<std::pair<std::string, std::string>> allActionKeys() const;

  // Each virtual key has a mask of its bound Alt, Ctrl+Alt, Shift+Alt and
  // Ctrl+Shift+Alt combinations (see altModifierBit()).
  AltKeyMasks altKeyMasksInContext(const std::string& context) const;

  // Creates the player's keys file with the explanatory header if it does
  // not exist yet. Never overwrites one. True if it exists or was created.
  static bool ensureUserKeysFile(const std::string& path, const std::string& languageName = "");

  // Validates a language code before building a path under keymaps/ (prevents
  // path traversal such as "../").
  static bool isValidLangCode(const std::string& code);

 private:
  void setKeys(const std::string& context, const std::string& actionId,
               const std::vector<KeyCombo>& keys);
  const std::vector<KeyCombo>* findKeys(const std::string& context, const std::string& actionId) const;

  struct ContextBindings {
    std::map<std::string, std::vector<KeyCombo>> actionToKeys;
    std::map<uint32_t, std::vector<std::string>> codeToActions;
    std::vector<std::string> assignmentOrder;
  };

  std::map<std::string, ContextBindings> contexts_;
};

struct QuickMatch {
  size_t index;
  bool ambiguous;
};
// The same available order may be listed twice; different available orders
// sharing the key are ambiguous. index == available.size() means no match.
QuickMatch matchQuickOrder(const std::vector<std::string>& wanted, const std::vector<std::string>& available);

}  // namespace bc
