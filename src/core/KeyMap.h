// BlindCraft - context-aware, language-cascaded key mapping.
// SPDX-License-Identifier: MIT
//
// Maps logical action identifiers (e.g. "layer.actions", "act.attack",
// "build.Terran_Barracks", "train.Terran_Marine") to KeyCombos, organized by
// named contexts (INI sections such as [quick.triggers], [quick.actions],
// [quick.produce], [quick.build], [quick.build_advanced]).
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
  // Removes all loaded contexts and bindings.
  void clear();

  // Populates built-in defaults (official StarCraft: Brood War hotkeys and
  // default layer triggers) so the game remains usable even if keymaps/ is absent.
  void loadDefaults();

  // Assigns `combo` to `actionId` within `context`. Any prior binding for the
  // same `actionId` in `context` is removed first so cascade overrides never
  // leave stale keys behind.
  void bind(const std::string& context, const std::string& actionId, const KeyCombo& combo);

  // Removes any binding for `actionId` in `context`.
  void unbind(const std::string& context, const std::string& actionId);

  // Parses INI-formatted keymap text (`[context]` + `actionId = KeyCombo`).
  // Lines with value "none" or empty unbind the action; malformed combos are
  // skipped safely. Returns the number of valid directives applied.
  size_t parse(const std::string& text);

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
  std::string overridesText(const KeyMap& base) const;

  // The player's own keys file for one language: keys/<code>.ini under
  // `keysDir`; "" for an unsafe code.
  static std::string userKeysFile(const std::string& keysDir, const std::string& langCode);

  // Writes `text` to `path` through a temporary file, so a crash never
  // leaves half a file. Makes the folder if need be.
  static bool writeFile(const std::string& path, const std::string& text);

  // The comment block at the top of a player's keys file.
  static std::string userFileHeader(const std::string& languageName);

  // Returns all normalized (lowercase) actionIds bound to `combo` in `context`.
  std::vector<std::string> actionsFor(const std::string& context, const KeyCombo& combo) const;

  // Returns the KeyCombo bound to `actionId` in `context`, if any.
  std::optional<KeyCombo> keyFor(const std::string& context, const std::string& actionId) const;

  // Returns every bound (context, actionId) pair currently stored in this KeyMap.
  // Useful for balance diagnostics and auditing keymap completeness.
  std::set<std::pair<std::string, std::string>> allActionKeys() const;

  // Returns a 256-entry lookup table marking every virtual-key code (0..255)
  // that appears with `alt == true` in `context`. Passed to KeyboardHook so
  // custom Alt triggers are captured dynamically without hardcoding.
  std::array<bool, 256> altVksInContext(const std::string& context) const;

  // Creates the player's keys file with the explanatory header if it does
  // not exist yet. Never overwrites one. True if it exists or was created.
  static bool ensureUserKeysFile(const std::string& path, const std::string& languageName = "");

  // Validates a language code before building a path under keymaps/ (prevents
  // path traversal such as "../").
  static bool isValidLangCode(const std::string& code);

 private:
  struct ContextBindings {
    std::map<std::string, uint32_t> actionToCode;
    std::map<uint32_t, std::vector<std::string>> codeToActions;
  };

  std::map<std::string, ContextBindings> contexts_;
};

}  // namespace bc
