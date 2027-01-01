// SPDX-License-Identifier: MIT
//
// Keys: one KeyMap for everything you can change. [rts] holds the Sound RTS
// controls, [classic], [classic.navigate] and [classic.select] hold Classic
// controls, [quick.triggers] holds the keys that open the quick layers, and
// [quick.actions], [quick.produce], [quick.build], [quick.build_advanced]
// hold the keys inside each layer. They come from built-in defaults, then
// keymaps/en.keys, keymaps/<language>.keys, then your own
// keys/<language>.ini next to BlindCraft.exe. The Key bindings menu shows
// the same keys and writes only that last file, for the language you're
// playing in: changing keys in English leaves Spanish alone.
//
// Runtime key handling resolves KeyEvents directly through KeyMap to
// ActionId (no intermediate virtual-key remap table). Assigning a key in the
// menu swaps conflicting bindings within coexisting contexts so no action is
// silently lost (inside a quick layer one letter may stand for several orders,
// one per race, so nothing is swapped there).
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../core/ActionRegistry.h"
#include "../core/KeyCombo.h"
#include "../core/Text.h"
#include "../platform/Win.h"
#include "Session.h"

using namespace BWAPI;

namespace bc {

namespace {

constexpr const char* kLayerContexts[] = {"quick.actions", "quick.produce", "quick.build", "quick.build_advanced"};
constexpr const char* kLayerNames[] = {"QUICK_LAYER_ACTIONS", "QUICK_LAYER_PRODUCE", "QUICK_LAYER_BUILD",
                                       "QUICK_LAYER_BUILD_ADV"};

// Formats an action's shortcut list for display in the Key bindings menu
// (e.g. "Shift+S, Alt+S", or the localized "no key" text when unbound).
std::string formatKeyList(const Context& ctx, const std::vector<KeyCombo>& keys) {
  if (keys.empty()) return ctx.t("KB_NO_KEY");
  std::string text;
  for (size_t i = 0; i < keys.size(); ++i) {
    if (i > 0) text += ", ";
    text += keys[i].name();
  }
  return text;
}

// Formats the translated menu label for a registered fixed action. When the
// action specifies a format argument (e.g. a compass direction key "DIR_N", a
// soldier slot key "SLOT_0", an action name "ACTION_ATTACK", or a literal
// marker/group number "2".."9"), resolves it according to `labelArgIsLangKey`.
std::string actionLabel(const Context& ctx, const ActionInfo& info) {
  if (info.labelArg && info.labelArg[0] != '\0') {
    const std::string argValue =
        info.labelArgIsLangKey ? ctx.t(info.labelArg) : std::string(info.labelArg);
    return ctx.t(info.labelLangKey, {argValue});
  }
  return ctx.t(info.labelLangKey);
}

// "terran_marine" -> Terran_Marine's type, and so on, as keymap names are lowercase.
template <class T, class Set>
T byName(const Set& all, const std::string& lowerName, T none) {
  for (const T& t : all)
    if (toLower(t.getName()) == lowerName) return t;
  return none;
}

}  // namespace

std::string Session::userKeysPath() const { return KeyMap::userKeysFile(ctx_.keysDir, ctx_.langCode); }

// Loads the full keymap cascade for the active language (built-in defaults ->
// keymaps/en.keys -> keymaps/<lang>.keys -> keys/<lang>.ini), migrates any
// legacy rts_keys setting, and synchronizes KeyboardHook's Alt capture table.
void Session::reloadKeys() {
  keysBase_.loadCascade(ctx_.keymapsDir, ctx_.langCode, "");
  keys_ = keysBase_;
  const std::string mine = userKeysPath();
  personalKeys_.clear();
  keysFile_ = KeyMap::readFile(mine);
  if (keysFile_.status == KeyMap::FileSnapshot::Status::Read) {
    keys_.parse(keysFile_.text, &personalKeys_);
  } else if (keysFile_.status == KeyMap::FileSnapshot::Status::Missing) {
    // Failure to create the optional template does not prevent play.
    KeyMap::savePersonalFile(mine, keysFile_, KeyMap::userFileHeader(ctx_.tr.primary().name));
  } else {
    if (ctx_.log) ctx_.log("Couldn't read personal keymap; leaving untouched: " + mine);
    warnUnreadableKeys();
  }
  if (keysFile_.status != KeyMap::FileSnapshot::Status::Error) migrateOldKeys();
  syncHookAltKeys();
}

void Session::warnUnreadableKeys() { ctx_.announce("KB_READ_FAILED", {userKeysPath()}); }

// Before alpha.46 the Sound RTS keys were "rts_keys = Ctrl+Q=Q;Q=Ctrl+Q" in
// blindcraft.ini (key pressed = the built-in key it acts as). They become
// this language's [rts] keys, once.
// Deprecated: alpha-only compatibility. Remove this migration when beta starts.
void Session::migrateOldKeys() {
  const std::string text = ctx_.config.getString("rts_keys", "");
  if (text.empty()) return;
  KeyMap staged = keys_;
  if (!staged.migrateLegacyRts(text, keysBase_, personalKeys_) || !saveKeys(std::move(staged), personalKeys_)) {
    if (ctx_.log) ctx_.log("Legacy rts_keys retained; migration was not applied.");
    return;
  }
  ctx_.config.set("rts_keys", "");
  if (!ctx_.saveConfig()) {
    ctx_.config.set("rts_keys", text);
    if (ctx_.log) ctx_.log("Legacy rts_keys retained; couldn't save blindcraft.ini.");
    return;
  }
  if (ctx_.log) ctx_.log("Moved the custom keys in blindcraft.ini to " + userKeysPath());
}

// Synchronizes KeyboardHook's exact Alt combinations with the active
// control scheme (Sound RTS or Classic). Called at startup, on language change,
// on binding save, and on layout switch so custom Alt bindings are captured
// dynamically while unbound Alt combos pass through to Windows/StarCraft.
void Session::syncHookAltKeys() {
  KeyMap::AltKeyMasks alts{};
  auto merge = [&](const char* context) {
    const auto ctxAlts = keys_.altKeyMasksInContext(context);
    for (size_t i = 0; i < alts.size(); ++i) alts[i] |= ctxAlts[i];
  };
  if (rts_) {
    if (quickLayer_ == QuickLayer::None) {
      merge(kContextRts);
      merge(kContextQuickTriggers);
    } else {
      merge(quickLayerContext(quickLayer_));
      const auto* pause = actionById(ActionId::RtsSettingsPause);
      for (const auto& key : keys_.keysFor(kContextRts, pause->configKey)) {
        if (key.alt && key.vk < alts.size()) {
          const KeyEvent event{KeyEvent::Kind::Key, key.vk, key.ctrl, key.shift, key.alt};
          if (resolveAction(event, {kContextRts}) == pause)
            alts[key.vk] |= altModifierBit(key.ctrl, key.shift);
        }
      }
    }
  } else {
    merge(kContextClassic);
    merge(mode_ == Mode::Select ? kContextClassicSelect : kContextClassicNavigate);
  }
  ctx_.keys.setCapturedAltKeys(alts);
  ctx_.keys.invalidateKeyRepeats();
}

bool Session::saveKeys(KeyMap staged, const KeyMap::ActionKeys& personal) {
  const std::string path = userKeysPath();
  const auto overrides = staged.overridesText(keysBase_, personal);
  if (!KeyMap::savePersonalFile(path, keysFile_, KeyMap::userFileHeader(ctx_.tr.primary().name) + overrides)) {
    if (ctx_.log) ctx_.log("Couldn't write " + path);
    return false;
  }
  // Use the serialized assignments as the source of truth for migration/retry.
  personalKeys_.clear();
  KeyMap applied = keysBase_;
  applied.parse(overrides, &personalKeys_);
  keys_ = std::move(applied);
  syncHookAltKeys();
  return true;
}

// Resolves the human-readable menu label for any binding: first checks the
// declarative ActionRegistry (covering [rts], [quick.triggers], [classic],
// [classic.navigate], and [classic.select]), then falls back to dynamic BWAPI
// order labels for the [quick.*] command-card layers.
std::string Session::keyLabel(const std::string& context, const std::string& id) const {
  if (const ActionInfo* info = actionByConfigKey(context, id)) {
    return actionLabel(ctx_, *info);
  }
  const size_t dot = id.find('.');
  const std::string kind = id.substr(0, dot), name = dot == std::string::npos ? "" : id.substr(dot + 1);
  if (kind == "act") {
    static const std::pair<const char*, const char*> acts[] = {
        {"move", "ACTION_MOVE"},           {"attack", "ACTION_ATTACK"},
        {"patrol", "ACTION_PATROL"},       {"hold", "ACTION_HOLD"},
        {"stop", "ACTION_STOP"},           {"smart", "ACTION_SMART"},
        {"return_cargo", "ACTION_RETURN_CARGO"}, {"repair", "ACTION_REPAIR"},
        {"siege", "ACTION_SIEGE"},         {"unsiege", "ACTION_UNSIEGE"},
        {"burrow", "ACTION_BURROW"},       {"unburrow", "ACTION_UNBURROW"},
        {"cloak", "ACTION_CLOAK"},         {"decloak", "ACTION_DECLOAK"},
        {"lift", "ACTION_LIFT"},           {"land", "ACTION_LAND"},
        {"rally", "ACTION_RALLY"},         {"load_target", "ACTION_LOAD_TARGET"},
        {"load_here", "ACTION_LOAD_HERE"}, {"unload_all", "ACTION_UNLOAD_ALL"},
        {"unload_from", "KB_UNLOAD_FROM"}, {"unload_there", "ACTION_UNLOAD_THERE"},
        {"get_in", "ACTION_GET_IN"},       {"cancel", "ACTION_CANCEL"}};
    for (const auto& a : acts)
      if (name == a.first) return ctx_.t(a.second);
    return id;
  }
  if (kind == "tech") {
    const TechType t = byName(TechTypes::allTechTypes(), name, TechTypes::None);
    return t == TechTypes::None ? id : d_.name(t);
  }
  if (kind == "research") {
    const TechType t = byName(TechTypes::allTechTypes(), name, TechTypes::None);
    return t == TechTypes::None ? id : ctx_.t("PAGE_RESEARCH") + ": " + d_.name(t);
  }
  if (kind == "upgrade") {
    const UpgradeType u = byName(UpgradeTypes::allUpgradeTypes(), name, UpgradeTypes::None);
    return u == UpgradeTypes::None ? id : ctx_.t("PAGE_UPGRADES") + ": " + d_.name(u);
  }
  const UnitType u = byName(UnitTypes::allUnitTypes(), name, UnitTypes::None);
  if (u == UnitTypes::None) return id;
  if (kind == "addon") return ctx_.t("ADDON_ITEM", {d_.name(u)});
  if (kind == "morph") return ctx_.t("MORPH_ITEM", {d_.name(u)});
  return d_.name(u);  // train., build.
}

// Builds and opens the accessible F10 -> Settings -> Key bindings menu for the
// active control scheme (Sound RTS or Classic) directly from ActionRegistry.
// Each action appears as a single row listing all of its active shortcuts;
// choosing an unbound action captures a key directly, while choosing a bound
// action opens openActionKeyMenu() so the player can change a shortcut, add
// another shortcut, or clear all shortcuts.
// When `quiet` is true, pushes the menu silently so post-action speech is not
// interrupted (even when returning to page 0, item 0).
void Session::openKeyBindings(size_t pageAt, size_t itemAt, bool quiet) {
  struct GroupPage {
    ActionUiGroup group;
    const char* titleKey;
  };
  Menu m;
  m.title = ctx_.t("KEY_BINDINGS") + ", " + ctx_.tr.primary().name;
  auto addItems = [this](MenuPage& page, const std::string& ctx, const std::string& id,
                         const std::string& label, size_t p) {
    const auto keys = keys_.keysFor(ctx, id);
    const auto defaults = keysBase_.keysFor(ctx, id);
    std::string text = label + ": " + formatKeyList(ctx_, keys);
    if (keys != defaults) text += ", " + ctx_.t("KB_CHANGED", {formatKeyList(ctx_, defaults)});
    const size_t i = page.items.size();
    if (keys.empty()) {
      // Unbound action: Enter jumps straight into capture so one keypress binds it back.
      page.items.push_back({text, [this, ctx, id, label, p, i] {
                              setCapturing(true, false);
                              captureCtx_ = ctx;
                              captureId_ = id;
                              captureCombo_ = std::nullopt;
                              captureLabel_ = label;
                              capturePage_ = p;
                              captureItem_ = i;
                              ctx_.say("KB_PRESS_NEW", {label});
                            }});
    } else {
      // Keep the Key bindings menu open underneath the action submenu so
      // pressing Escape in the submenu returns directly to this exact row.
      page.items.push_back({text,
                            [this, ctx, id, label, p, i] { openActionKeyMenu(ctx, id, label, p, i); },
                            true});
    }
  };
  // Adds a MenuPage populated from ActionRegistry entries in `ctx` (optionally
  // filtered to a single ActionUiGroup), skipping any empty page so page
  // indices stay aligned with MenuStack::push().
  auto addRegistryPage = [&](const char* titleKey, const char* ctx,
                             std::optional<ActionUiGroup> group = std::nullopt) {
    MenuPage page{ctx_.t(titleKey), {}};
    const size_t pageIndex = m.pages.size();
    for (const ActionInfo* info : actionsInContext(ctx)) {
      if (!info->showInMenu) continue;
      if (group && info->group != *group) continue;
      addItems(page, ctx, info->configKey, actionLabel(ctx_, *info), pageIndex);
    }
    if (!page.items.empty()) m.pages.push_back(std::move(page));
  };

  if (rts_) {
    static constexpr GroupPage kRtsPages[] = {
        {ActionUiGroup::Map, "KB_PAGE_MAP"},
        {ActionUiGroup::Targets, "KB_PAGE_TARGETS"},
        {ActionUiGroup::Units, "KB_PAGE_UNITS"},
        {ActionUiGroup::Orders, "KB_PAGE_ORDERS"},
        {ActionUiGroup::Info, "KB_PAGE_INFO"},
        {ActionUiGroup::Settings, "KB_PAGE_SETTINGS"},
    };
    for (const GroupPage& gp : kRtsPages) addRegistryPage(gp.titleKey, kContextRts, gp.group);
    // Quick layers: the triggers that open them, followed by one page per layer.
    addRegistryPage("KB_PAGE_QUICK", kContextQuickTriggers);
    for (size_t l = 0; l < 4; ++l) {
      MenuPage page{ctx_.t(kLayerNames[l]), {}};
      const size_t pageIndex = m.pages.size();
      // Bound now or in the standard set, so one taken away can be given back.
      std::vector<std::string> ids = keysBase_.actions(kLayerContexts[l]);
      for (const std::string& id : keys_.actions(kLayerContexts[l]))
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
      std::vector<std::pair<std::string, std::string>> labelled;  // label, id: listed by name
      for (const std::string& id : ids) labelled.emplace_back(keyLabel(kLayerContexts[l], id), id);
      std::sort(labelled.begin(), labelled.end());
      for (const auto& li : labelled) addItems(page, kLayerContexts[l], li.second, li.first, pageIndex);
      if (!page.items.empty()) m.pages.push_back(std::move(page));
    }
  } else {
    static constexpr GroupPage kClassicPages[] = {
        {ActionUiGroup::Map, "KB_PAGE_MAP"},
        {ActionUiGroup::Units, "KB_PAGE_UNITS"},
        {ActionUiGroup::Orders, "KB_PAGE_ORDERS"},
        {ActionUiGroup::Info, "KB_PAGE_INFO"},
        {ActionUiGroup::Settings, "KB_PAGE_SETTINGS"},
    };
    for (const GroupPage& gp : kClassicPages) addRegistryPage(gp.titleKey, kContextClassic, gp.group);
    addRegistryPage("KB_PAGE_NAVIGATE", kContextClassicNavigate);
    addRegistryPage("KB_PAGE_SELECT", kContextClassicSelect);
  }

  MenuPage reset{ctx_.t("KB_PAGE_RESET"), {}};
  const std::string changes = keys_.overridesText(keysBase_, personalKeys_);
  const int changed = static_cast<int>(std::count(changes.begin(), changes.end(), '='));
  const size_t resetPage = m.pages.size();
  reset.items.push_back({ctx_.t("KB_RESET_ALL", {arg(changed)}), [this, resetPage] {
    if (saveKeys(keysBase_, {})) {
      ctx_.say("KB_RESET_DONE");
    } else {
      ctx_.audio.error();
      ctx_.say("KB_SAVE_FAILED", {userKeysPath()});
    }
    openKeyBindings(resetPage, 0, true);
  }});
  reset.items.push_back({ctx_.t("KB_FILE_NOTE", {ctx_.tr.primary().name, "keys\\" + ctx_.langCode + ".ini"}), nullptr});
  reset.items.push_back({ctx_.t("KB_NOTE"), nullptr});
  m.pages.push_back(std::move(reset));
  m.page = std::min(pageAt, m.pages.size() - 1);
  m.item = m.pages[m.page].items.empty() ? 0 : std::min(itemAt, m.pages[m.page].items.size() - 1);
  menus_.clear();
  if (!quiet) openMenu(std::move(m));
  else menus_.pushQuiet(std::move(m));
  if (!quiet && keysFile_.status == KeyMap::FileSnapshot::Status::Error) warnUnreadableKeys();
}

// Opens the per-action submenu for a bound action, pushed on top of the Key
// bindings menu so Escape returns straight back to the same row. Lets the
// player replace any existing shortcut, add an additional shortcut without
// overwriting existing ones, or clear all shortcuts (persisted as `none`).
void Session::openActionKeyMenu(const std::string& ctx, const std::string& id, const std::string& label,
                                size_t pageIndex, size_t itemIndex) {
  Menu m;
  m.title = label;
  MenuPage page{label, {}};
  const auto keys = keys_.keysFor(ctx, id);
  for (const KeyCombo& k : keys) {
    page.items.push_back({ctx_.t("KB_CHANGE_KEY", {k.name()}), [this, ctx, id, label, k, pageIndex, itemIndex] {
                            menus_.clear();
                            setCapturing(true, false);
                            captureCtx_ = ctx;
                            captureId_ = id;
                            captureCombo_ = k;
                            captureLabel_ = label;
                            capturePage_ = pageIndex;
                            captureItem_ = itemIndex;
                            ctx_.say("KB_PRESS_NEW", {label});
                          }});
  }
  page.items.push_back({ctx_.t("KB_ADD_KEY"), [this, ctx, id, label, pageIndex, itemIndex] {
                          menus_.clear();
                          setCapturing(true, true);
                          captureCtx_ = ctx;
                          captureId_ = id;
                          captureCombo_ = std::nullopt;
                          captureLabel_ = label;
                          capturePage_ = pageIndex;
                          captureItem_ = itemIndex;
                          ctx_.say("KB_PRESS_ADD", {label});
                        }});
  page.items.push_back({ctx_.t("KB_CLEAR_KEYS"), [this, ctx, id, label, pageIndex, itemIndex] {
                          auto staged = keys_;
                          auto personal = personalKeys_;
                          staged.unbind(ctx, id);
                          personal.emplace(ctx, id);
                          if (saveKeys(std::move(staged), personal)) {
                            ctx_.say("KB_CLEARED", {label});
                          } else {
                            ctx_.audio.error();
                            ctx_.say("KB_SAVE_FAILED", {userKeysPath()});
                          }
                          openKeyBindings(pageIndex, itemIndex, true);
                        }});
  m.pages.push_back(std::move(page));
  openMenu(std::move(m));
}

// Updates the local key-capture state and synchronizes KeyboardHook so Alt
// combinations and chat-start triggers are intercepted only while waiting for
// a new shortcut in the Key bindings menu.
void Session::setCapturing(bool on, bool adding) {
  capturing_ = on;
  captureAdding_ = on && adding;
  ctx_.keys.setCapturingKey(on);
}

// Captures the next key after choosing an action: replaces or adds a shortcut,
// swaps or removes conflicting bindings in coexisting contexts, saves the
// player's overrides for the active language, and refreshes quietly.
bool Session::captureKey(const KeyEvent& k) {
  if (!capturing_) return false;
  if (k.repeat) return true;
  KeyCombo pressed;
  pressed.vk = k.vk;
  pressed.ctrl = k.ctrl;
  pressed.shift = k.shift;
  pressed.alt = k.alt;
  if (k.vk == vkey::Escape) {
    setCapturing(false);
    ctx_.say("KB_CANCELLED");
    openKeyBindings(capturePage_, captureItem_, true);
    return true;
  }
  // In Classic mode KeyboardHook reserves Shift+Enter to open StarCraft's chat
  // line (just as F7 is reserved in Sound RTS), so reject it during capture.
  const bool classicChatKey = !rts_ && isClassicChatKey(pressed);
  if (isReservedSystemKey(pressed) || classicChatKey || pressed.name().empty()) {
    ctx_.audio.error();
    ctx_.say("KB_RESERVED", {pressed.name().empty() ? ctx_.t("KB_THAT_KEY") : pressed.name()});
    return true;  // still waiting
  }
  const bool adding = captureAdding_;
  setCapturing(false);
  const auto old = captureCombo_;
  const auto ownKeys = keys_.keysFor(captureCtx_, captureId_);
  if (std::find(ownKeys.begin(), ownKeys.end(), pressed) != ownKeys.end()) {
    ctx_.say("KB_UNCHANGED", {captureLabel_, pressed.name()});
    openKeyBindings(capturePage_, captureItem_, true);
    return true;
  }
  auto staged = keys_;
  auto personal = personalKeys_;
  const auto displaced = staged.rebind(captureCtx_, captureId_, old, pressed);
  personal.emplace(captureCtx_, captureId_);
  for (const auto& d : displaced) personal.emplace(d.context, d.action);
  if (!saveKeys(std::move(staged), personal)) {
    ctx_.audio.error();
    ctx_.say("KB_SAVE_FAILED", {userKeysPath()});
    openKeyBindings(capturePage_, captureItem_, true);
    return true;
  }

  auto joinLabels = [&](bool wantSwapped) {
    std::vector<std::string> seen;
    std::string labels;
    for (const auto& d : displaced) {
      if (d.swapped != wantSwapped) continue;
      const std::string lbl = keyLabel(d.context, d.action);
      if (std::find(seen.begin(), seen.end(), lbl) != seen.end()) continue;
      seen.push_back(lbl);
      if (!labels.empty()) labels += ", ";
      labels += lbl;
    }
    return labels;
  };
  const std::string swappedLabels = joinLabels(true);
  const std::string removedLabels = joinLabels(false);

  if (!swappedLabels.empty() && old) {
    ctx_.say("KB_SWAPPED", {captureLabel_, pressed.name(), swappedLabels, old->name()});
    if (!removedLabels.empty()) {
      ctx_.say("KB_SET_DISPLACED", {captureLabel_, pressed.name(), removedLabels}, false);
    }
  } else if (!removedLabels.empty()) {
    ctx_.say("KB_SET_DISPLACED", {captureLabel_, pressed.name(), removedLabels});
  } else if (adding) {
    ctx_.say("KB_ADDED", {captureLabel_, pressed.name()});
  } else {
    ctx_.say("KB_SET", {captureLabel_, pressed.name()});
  }
  openKeyBindings(capturePage_, captureItem_, true);
  return true;
}

} // namespace bc
