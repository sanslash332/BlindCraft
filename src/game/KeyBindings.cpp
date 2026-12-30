// SPDX-License-Identifier: MIT
//
// Keys: one KeyMap for everything you can change. [rts] holds the Sound RTS
// controls, [quick.triggers] the keys that open the quick layers, and
// [quick.actions], [quick.produce], [quick.build], [quick.build_advanced]
// the keys inside each layer. They come from built-in defaults, then
// keymaps/en.keys, keymaps/<language>.keys, then your own
// keys/<language>.ini next to BlindCraft.exe. The Key bindings menu shows
// the same keys and writes only that last file, for the language you're
// playing in: changing keys in English leaves Spanish alone.
//
// The Sound RTS handler keeps its built-in keys; a remap table turns the key
// you press into the built-in key of the action it now does. Assigning a key
// in the menu swaps: whatever the new key did moves to the action's old key,
// so no action is ever lost (inside a quick layer one letter may stand for
// several orders, one per race, so there nothing is swapped).
#include <algorithm>
#include <cctype>

#include "../core/KeyCombo.h"
#include "../core/Text.h"
#include "../platform/Win.h"
#include "Session.h"

using namespace BWAPI;

namespace bc {

namespace {

uint32_t combo(const char* text) {
  KeyCombo k;
  KeyCombo::parse(text, k);
  return k.code();
}

// Keys that must stay where they are: the game menu (the way back into
// this menu), keys to StarCraft, chat, Escape (cancels a new key), the bug
// report and switching control schemes.
bool reserved(const KeyCombo& k) {
  return k.vk == VK_F10 || k.vk == VK_F11 || k.vk == VK_F7 || k.vk == VK_ESCAPE || k.vk == VK_SNAPSHOT ||
         (k.vk == VK_F1 && k.ctrl && k.shift) || (k.vk == VK_F2 && k.ctrl && k.shift);
}

constexpr const char* kRts = "rts";
constexpr const char* kTriggers = "quick.triggers";
// Contexts where a key does one thing at a time, so a new key swaps.
bool global(const std::string& ctx) { return ctx == kRts || ctx == kTriggers; }

const char* kLayerContexts[] = {"quick.actions", "quick.produce", "quick.build", "quick.build_advanced"};
const char* kLayerNames[] = {"QUICK_LAYER_ACTIONS", "QUICK_LAYER_PRODUCE", "QUICK_LAYER_BUILD", "QUICK_LAYER_BUILD_ADV"};

// "terran_marine" -> Terran_Marine's type, and so on, as keymap names are lowercase.
template <class T, class Set>
T byName(const Set& all, const std::string& lowerName, T none) {
  for (const T& t : all)
    if (toLower(t.getName()) == lowerName) return t;
  return none;
}

}  // namespace

std::vector<Session::Binding> Session::rtsBindings() const {
  std::vector<Binding> b;
  auto add = [&](int group, const std::string& id, const std::string& label, const std::string& key) {
    b.push_back({group, id, label, combo(key.c_str())});
  };
  auto t = [this](const char* key, std::initializer_list<std::string> args = {}) { return ctx_.t(key, args); };
  // 0: map
  add(0, "map.north", t("KB_SQUARE", {t("DIR_N")}), "Up");
  add(0, "map.south", t("KB_SQUARE", {t("DIR_S")}), "Down");
  add(0, "map.west", t("KB_SQUARE", {t("DIR_W")}), "Left");
  add(0, "map.east", t("KB_SQUARE", {t("DIR_E")}), "Right");
  add(0, "map.north5", t("KB_SQUARE5", {t("DIR_N")}), "Shift+Up");
  add(0, "map.south5", t("KB_SQUARE5", {t("DIR_S")}), "Shift+Down");
  add(0, "map.west5", t("KB_SQUARE5", {t("DIR_W")}), "Shift+Left");
  add(0, "map.east5", t("KB_SQUARE5", {t("DIR_E")}), "Shift+Right");
  add(0, "squares.own_next", t("KB_YOUR_SQUARES_NEXT"), "Page Down");
  add(0, "squares.own_prev", t("KB_YOUR_SQUARES_PREV"), "Page Up");
  add(0, "squares.enemy_next", t("KB_ENEMY_SQUARES_NEXT"), "Ctrl+Page Down");
  add(0, "squares.enemy_prev", t("KB_ENEMY_SQUARES_PREV"), "Ctrl+Page Up");
  add(0, "squares.resources_next", t("KB_RES_SQUARES_NEXT"), "Shift+Page Down");
  add(0, "squares.resources_prev", t("KB_RES_SQUARES_PREV"), "Shift+Page Up");
  add(0, "squares.unexplored_next", t("KB_UNEXPLORED_NEXT"), "Alt+Page Down");
  add(0, "squares.unexplored_prev", t("KB_UNEXPLORED_PREV"), "Alt+Page Up");
  add(0, "map.zoom", t("KB_ZOOM"), "F8");
  add(0, "map.base", t("KB_BASE"), "Ctrl+Home");
  add(0, "map.alert", t("KB_ALERT"), "Backquote");
  for (int i = 2; i <= 5; ++i) {
    const std::string n = std::to_string(i);
    add(0, "marker" + n + ".go", t("KB_MARKER_GO", {n}), n);
    add(0, "marker" + n + ".set", t("KB_MARKER_SET", {n}), "Ctrl+" + n);
  }
  // 1: targets
  add(1, "target.next", t("KB_TARGET_NEXT"), "Tab");
  add(1, "target.prev", t("KB_TARGET_PREV"), "Shift+Tab");
  add(1, "target.useful", t("KB_TARGET_USEFUL"), "Ctrl+Tab");
  add(1, "target.examine", t("KB_EXAMINE"), "Slash");
  // 2: choosing units
  add(2, "units.here", t("KB_Q"), "Q");
  add(2, "units.here_back", t("KB_Q_BACK"), "Shift+Q");
  add(2, "units.map", t("KB_Q_MAP"), "Ctrl+Q");
  add(2, "buildings.production", t("KB_W"), "W");
  add(2, "buildings.idle", t("KB_W_IDLE"), "Alt+W");
  add(2, "buildings.all", t("KB_W_ALL"), "Ctrl+W");
  add(2, "workers.next", t("KB_E"), "E");
  add(2, "workers.back", t("KB_E_BACK"), "Shift+E");
  add(2, "workers.idle", t("KB_E_IDLE"), "Alt+E");
  add(2, "workers.idle2", t("KB_E_IDLE2"), "Apostrophe");
  add(2, "workers.all", t("KB_E_ALL"), "Ctrl+E");
  add(2, "workers.report", t("KB_E_REPORT"), "Ctrl+Shift+E");
  add(2, "workers.square", t("KB_D"), "D");
  add(2, "workers.square_idle", t("KB_D_IDLE"), "Alt+D");
  add(2, "soldiers.square", t("KB_S"), "S");
  add(2, "soldiers.all", t("KB_S_ALL"), "Ctrl+S");
  add(2, "units.square_both", t("KB_S_BOTH"), "Shift+S");
  add(2, "units.same_type", t("KB_SAME_TYPE"), "1");
  add(2, "units.same_type_map", t("KB_SAME_TYPE_MAP"), "Ctrl+1");
  add(2, "units.nobody", t("KB_NOBODY"), "0");
  static const char* one[] = {"R", "T", "Y", "U", "I", "O", "P"};
  static const char* all[] = {"F", "G", "H", "J", "K", "L", "Semicolon"};
  for (int i = 0; i < 7; ++i) {
    const std::string kind = t(("SLOT_" + std::to_string(i)).c_str());
    const std::string k = "kind" + std::to_string(i + 1);
    add(2, k + ".one", t("KB_KIND_ONE", {kind}), one[i]);
    add(2, k + ".back", t("KB_KIND_ONE_BACK", {kind}), "Shift+" + std::string(one[i]));
    add(2, k + ".map", t("KB_KIND_ALL_MAP", {kind}), "Ctrl+" + std::string(one[i]));
    add(2, k + ".types_map", t("KB_KIND_TYPE_MAP", {kind}), "Ctrl+Shift+" + std::string(one[i]));
    add(2, k + ".square", t("KB_KIND_ALL_HERE", {kind}), all[i]);
    add(2, k + ".types_square", t("KB_KIND_TYPE_HERE", {kind}), "Shift+" + std::string(all[i]));
  }
  for (int g = 6; g <= 9; ++g) {
    const std::string n = std::to_string(g);
    add(2, "group" + n + ".recall", t("KB_GROUP_RECALL", {n}), n);
    add(2, "group" + n + ".set", t("KB_GROUP_SET", {n}), "Ctrl+" + n);
    add(2, "group" + n + ".add", t("KB_GROUP_ADD", {n}), "Shift+" + n);
  }
  // 3: orders
  add(3, "order.next", t("KB_ORDER_NEXT"), "A");
  add(3, "order.prev", t("KB_ORDER_PREV"), "Shift+A");
  add(3, "order.go", t("KB_ORDER_GO"), "Enter");
  add(3, "order.queue", t("KB_ORDER_QUEUE"), "Shift+Enter");
  add(3, "order.default", t("KB_DEFAULT_ORDER"), "Backspace");
  add(3, "order.default_queue", t("KB_DEFAULT_QUEUE"), "Shift+Backspace");
  add(3, "order.repeat", t("KB_REPEAT_ORDER"), "Alt+G");
  add(3, "order.rechoose", t("KB_RECHOOSE_ORDER"), "Alt+R");
  add(3, "build.find", t("KB_BUILD_FIND"), "B");
  add(3, "build.find_home", t("KB_BUILD_FIND_HOME"), "Shift+B");
  add(3, "build.here", t("KB_BUILD_HERE"), "N");
  add(3, "build.layer", t("KB_BUILD_LAYER"), "Ctrl+N");
  add(3, "rally.set", t("KB_RALLY_SET"), "M");
  add(3, "rally.go", t("KB_RALLY_GO"), "Shift+M");
  add(3, "rally.clear", t("KB_RALLY_CLEAR"), "Ctrl+Shift+M");
  // 4: information
  add(4, "info.minerals", t("KB_MINERALS"), "Z");
  add(4, "info.gas", t("KB_GAS"), "X");
  add(4, "info.supply", t("KB_SUPPLY"), "C");
  add(4, "info.health", t("KB_HEALTH"), "V");
  add(4, "info.status_follow", t("KB_STATUS_FOLLOW"), "Space");
  add(4, "info.help", t("KB_HELP"), "F1");
  add(4, "info.repeat", t("KB_REPEAT"), "F2");
  add(4, "info.previous", t("KB_PREVIOUS"), "F5");
  add(4, "info.time", t("KB_TIME"), "F3");
  add(4, "info.production", t("KB_PRODUCTION"), "F4");
  add(4, "info.map", t("KB_MAP_INFO"), "F9");
  add(4, "info.enemies", t("KB_ENEMIES"), "Shift+F9");
  add(4, "info.mission", t("KB_MISSION"), "Ctrl+F9");
  // 5: settings
  add(5, "settings.volume_up", t("KB_VOLUME_UP"), "Home");
  add(5, "settings.volume_down", t("KB_VOLUME_DOWN"), "End");
  add(5, "settings.faster", t("KB_FASTER"), "Ctrl+Equals");
  add(5, "settings.slower", t("KB_SLOWER"), "Ctrl+Minus");
  add(5, "settings.pause", t("KB_PAUSE"), "Pause");
  add(5, "settings.speech", t("KB_SPEECH"), "F12");
  add(5, "settings.language", t("KB_LANGUAGE"), "Ctrl+F12");
  add(5, "settings.sounds", t("KB_SOUNDS"), "Ctrl+M");
  return b;
}

std::string Session::userKeysPath() const { return KeyMap::userKeysFile(ctx_.keysDir, ctx_.langCode); }

void Session::reloadKeys() {
  KeyMap builtIn;
  for (const Binding& b : rtsBindings()) builtIn.bind(kRts, b.id, KeyCombo::fromCode(b.def));
  keysBase_.loadCascade(ctx_.keymapsDir, ctx_.langCode, "", &builtIn);
  keys_ = keysBase_;
  const std::string mine = userKeysPath();
  if (!mine.empty()) {
    keys_.loadFile(mine);
    KeyMap::ensureUserKeysFile(mine, ctx_.tr.primary().name);
  }
  migrateOldKeys();
  rebuildRemap();
}

// Before alpha.46 the Sound RTS keys were "rts_keys = Ctrl+Q=Q;Q=Ctrl+Q" in
// blindcraft.ini (key pressed = the built-in key it acts as). They become
// this language's [rts] keys, once.
void Session::migrateOldKeys() {
  const std::string text = ctx_.config.getString("rts_keys", "");
  if (text.empty()) return;
  std::map<uint32_t, uint32_t> old;
  size_t pos = 0;
  while (pos < text.size() && old.size() < 400) {
    size_t end = text.find(';', pos);
    if (end == std::string::npos) end = text.size();
    const std::string pair = text.substr(pos, end - pos);
    pos = end + 1;
    const size_t eq = pair.rfind('=');  // the Equals key is spelled out
    if (eq == std::string::npos) continue;
    KeyCombo from, to;
    if (KeyCombo::parse(pair.substr(0, eq), from) && KeyCombo::parse(pair.substr(eq + 1), to) && !(from == to))
      old[from.code()] = to.code();
  }
  for (const Binding& b : rtsBindings()) {
    uint32_t phys = old.count(b.def) ? 0 : b.def;  // its own key, unless that now does something else
    for (const auto& r : old)
      if (r.second == b.def) phys = r.first;
    if (phys == b.def) continue;
    if (phys) keys_.bind(kRts, b.id, KeyCombo::fromCode(phys));
    else keys_.unbind(kRts, b.id);
  }
  if (saveKeys()) {
    ctx_.config.set("rts_keys", "");
    ctx_.saveConfig();
    if (ctx_.log) ctx_.log("Moved the custom keys in blindcraft.ini to " + userKeysPath());
  }
}

void Session::rebuildRemap() {
  remap_.clear();
  std::map<uint32_t, uint32_t> claimed;  // key pressed -> built-in key of its action
  for (const Binding& b : rtsBindings()) {
    const auto k = keys_.keyFor(kRts, b.id);
    if (!k || reserved(*k)) continue;
    if (claimed.count(k->code())) {
      if (ctx_.log) ctx_.log("Keys: " + k->name() + " is given to two actions; " + b.id + " keeps none");
      continue;
    }
    claimed[k->code()] = b.def;
  }
  for (const auto& c : claimed)
    if (c.first != c.second) remap_[c.first] = c.second;
  // A built-in key whose action moved, and that nothing else took, does nothing.
  for (const Binding& b : rtsBindings())
    if (!claimed.count(b.def) && !reserved(KeyCombo::fromCode(b.def))) remap_[b.def] = 0;
  // The hook passes Alt keys to StarCraft unless they're BlindCraft's: tell it which.
  std::array<bool, 256> alts{};
  for (const char* c : {kRts, kTriggers, "quick.actions", "quick.produce", "quick.build", "quick.build_advanced"}) {
    const auto a = keys_.altVksInContext(c);
    for (size_t i = 0; i < alts.size(); ++i) alts[i] = alts[i] || a[i];
  }
  ctx_.keys.setExtraAltKeys(alts);
}

bool Session::saveKeys() {
  const std::string path = userKeysPath();
  if (path.empty()) return false;
  const bool ok = KeyMap::writeFile(path, KeyMap::userFileHeader(ctx_.tr.primary().name) + keys_.overridesText(keysBase_));
  rebuildRemap();
  if (!ok && ctx_.log) ctx_.log("Couldn't write " + path);
  return ok;
}

bool Session::applyRemap(KeyEvent& k) const {
  KeyCombo c;
  c.vk = k.vk;
  c.ctrl = k.ctrl;
  c.shift = k.shift;
  c.alt = k.alt;
  auto it = remap_.find(c.code());
  if (it == remap_.end()) return true;
  if (it->second == 0) return false;
  const KeyCombo to = KeyCombo::fromCode(it->second);
  k.vk = to.vk;
  k.ctrl = to.ctrl;
  k.shift = to.shift;
  k.alt = to.alt;
  return true;
}

// What an action is called in the menu.
std::string Session::keyLabel(const std::string& context, const std::string& id) const {
  if (context == kRts) {
    for (const Binding& b : rtsBindings())
      if (b.id == id) return b.label;
    return id;
  }
  if (context == kTriggers) {
    static const std::pair<const char*, const char*> layers[] = {{"layer.actions", "QUICK_LAYER_ACTIONS"},
                                                                 {"layer.produce", "QUICK_LAYER_PRODUCE"},
                                                                 {"layer.build", "QUICK_LAYER_BUILD"},
                                                                 {"layer.build_advanced", "QUICK_LAYER_BUILD_ADV"}};
    for (const auto& l : layers)
      if (id == l.first) return ctx_.t("KB_QUICK_TRIGGER", {ctx_.t(l.second)});
    return id;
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

void Session::openKeyBindings(size_t pageAt, size_t itemAt) {
  static const char* pages[] = {"KB_PAGE_MAP", "KB_PAGE_TARGETS", "KB_PAGE_UNITS", "KB_PAGE_ORDERS", "KB_PAGE_INFO",
                                "KB_PAGE_SETTINGS"};
  Menu m;
  m.title = ctx_.t("KEY_BINDINGS") + ", " + ctx_.tr.primary().name;
  auto item = [this](const std::string& ctx, const std::string& id, const std::string& label, size_t p, size_t i) {
    const auto now = keys_.keyFor(ctx, id);
    const auto usual = keysBase_.keyFor(ctx, id);
    std::string text = label + ": " + (now ? now->name() : ctx_.t("KB_NO_KEY"));
    if ((now ? now->code() : 0) != (usual ? usual->code() : 0))
      text += ", " + ctx_.t("KB_CHANGED", {usual ? usual->name() : ctx_.t("KB_NO_KEY")});
    return MenuItem{text, [this, ctx, id, label, p, i] {
                      capturing_ = true;
                      captureCtx_ = ctx;
                      captureId_ = id;
                      captureLabel_ = label;
                      capturePage_ = p;
                      captureItem_ = i;
                      ctx_.say("KB_PRESS_NEW", {label});
                    }};
  };
  const auto all = rtsBindings();
  for (int g = 0; g < 6; ++g) {
    MenuPage page{ctx_.t(pages[g]), {}};
    for (const Binding& b : all)
      if (b.group == g) page.items.push_back(item(kRts, b.id, b.label, static_cast<size_t>(g), page.items.size()));
    m.pages.push_back(std::move(page));
  }
  // The quick layers: the keys that open them, then a page for each.
  {
    MenuPage page{ctx_.t("KB_PAGE_QUICK"), {}};
    for (const std::string& id : keys_.actions(kTriggers))
      page.items.push_back(item(kTriggers, id, keyLabel(kTriggers, id), m.pages.size(), page.items.size()));
    m.pages.push_back(std::move(page));
  }
  for (int l = 0; l < 4; ++l) {
    MenuPage page{ctx_.t(kLayerNames[l]), {}};
    // Bound now or in the standard set, so one taken away can be given back.
    std::vector<std::string> ids = keysBase_.actions(kLayerContexts[l]);
    for (const std::string& id : keys_.actions(kLayerContexts[l]))
      if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
    std::vector<std::pair<std::string, std::string>> labelled;  // label, id: listed by name
    for (const std::string& id : ids) labelled.emplace_back(keyLabel(kLayerContexts[l], id), id);
    std::sort(labelled.begin(), labelled.end());
    for (const auto& li : labelled)
      page.items.push_back(item(kLayerContexts[l], li.second, li.first, m.pages.size(), page.items.size()));
    m.pages.push_back(std::move(page));
  }
  MenuPage reset{ctx_.t("KB_PAGE_RESET"), {}};
  const std::string changes = keys_.overridesText(keysBase_);
  const int changed = static_cast<int>(std::count(changes.begin(), changes.end(), '='));
  const size_t resetPage = m.pages.size();
  reset.items.push_back({ctx_.t("KB_RESET_ALL", {arg(changed)}), [this, resetPage] {
    keys_ = keysBase_;
    saveKeys();
    ctx_.say("KB_RESET_DONE");
    openKeyBindings(resetPage, 0);
  }});
  reset.items.push_back({ctx_.t("KB_FILE_NOTE", {ctx_.tr.primary().name, "keys\\" + ctx_.langCode + ".ini"}), nullptr});
  reset.items.push_back({ctx_.t("KB_NOTE"), nullptr});
  m.pages.push_back(std::move(reset));
  m.page = std::min(pageAt, m.pages.size() - 1);
  m.item = m.pages[m.page].items.empty() ? 0 : std::min(itemAt, m.pages[m.page].items.size() - 1);
  menus_.clear();
  if (pageAt == 0 && itemAt == 0) openMenu(std::move(m));
  else menus_.pushQuiet(std::move(m));
}

// The key after choosing an action: becomes that action's key.
bool Session::captureKey(const KeyEvent& k) {
  if (!capturing_) return false;
  if (k.repeat) return true;
  KeyCombo pressed;
  pressed.vk = k.vk;
  pressed.ctrl = k.ctrl;
  pressed.shift = k.shift;
  pressed.alt = k.alt;
  if (k.vk == VK_ESCAPE) {
    capturing_ = false;
    ctx_.say("KB_CANCELLED");
    openKeyBindings(capturePage_, captureItem_);
    return true;
  }
  if (reserved(pressed) || pressed.name().empty()) {
    ctx_.audio.error();
    ctx_.say("KB_RESERVED", {pressed.name().empty() ? ctx_.t("KB_THAT_KEY") : pressed.name()});
    return true;  // still waiting
  }
  capturing_ = false;
  const auto old = keys_.keyFor(captureCtx_, captureId_);
  if (old && old->code() == pressed.code()) {
    ctx_.say("KB_UNCHANGED", {captureLabel_, pressed.name()});
    openKeyBindings(capturePage_, captureItem_);
    return true;
  }
  // The Sound RTS keys and the layer keys share one keyboard: whatever the
  // new key did there moves to this action's old key (or loses its key).
  std::vector<std::pair<std::string, std::string>> displaced;
  if (global(captureCtx_))
    for (const char* c : {kRts, kTriggers})
      for (const std::string& other : keys_.actionsFor(c, pressed))
        if (!(c == captureCtx_ && other == captureId_)) displaced.emplace_back(c, other);
  keys_.bind(captureCtx_, captureId_, pressed);
  for (const auto& d : displaced) {
    if (old) keys_.bind(d.first, d.second, *old);
    else keys_.unbind(d.first, d.second);
  }
  if (!saveKeys()) {
    ctx_.audio.error();
    ctx_.say("KB_SAVE_FAILED", {userKeysPath()});
  }
  if (!displaced.empty() && old)
    ctx_.say("KB_SWAPPED", {captureLabel_, pressed.name(), keyLabel(displaced[0].first, displaced[0].second), old->name()});
  else
    ctx_.say("KB_SET", {captureLabel_, pressed.name()});
  openKeyBindings(capturePage_, captureItem_);
  return true;
}

} // namespace bc
