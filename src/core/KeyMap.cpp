// SPDX-License-Identifier: MIT
#include "KeyMap.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

#include "ActionRegistry.h"
#include "Text.h"

namespace bc {

namespace {

// Upper bound on keymap file size (512 KB) to prevent malformed files from
// consuming excessive memory.
constexpr size_t kMaxKeyMapBytes = 512 * 1024;

// Complete built-in default table for every BlindCraft control context:
//   - [rts]: Sound RTS scheme defaults (including alternate bindings).
//   - [classic], [classic.navigate], [classic.select]: BlindCraft Classic defaults.
//   - [quick.triggers] and [quick.actions/produce/build/build_advanced]:
//     StarCraft: Brood War's classic English command-card hotkeys, adjusted
//     only where BlindCraft adds extra orders (such as load_here, unload_there,
//     get_in, cancel) so no two orders available on the same unit collide.
// Kept in exact 1-to-1 parity with keymaps/en.keys (verified by test_core).
// Reference: StarCraft: Brood War 1.16.1 command card hotkeys
// (https://liquipedia.net/starcraft/Hotkeys).
constexpr const char* kDefaultKeyMapText = R"(# Built-in defaults for BlindCraft controls and quick-command layers.
[rts]
map.north = Up
map.south = Down
map.west = Left
map.east = Right
map.north5 = Shift+Up
map.south5 = Shift+Down
map.west5 = Shift+Left
map.east5 = Shift+Right
squares.own_next = Page Down
squares.own_prev = Page Up
squares.enemy_next = Ctrl+Page Down
squares.enemy_prev = Ctrl+Page Up
squares.resources_next = Shift+Page Down
squares.resources_prev = Shift+Page Up
squares.unexplored_next = Alt+Page Down
squares.unexplored_prev = Alt+Page Up
map.zoom = F8
map.base = Ctrl+Home
map.alert = Backquote
marker2.go = 2
marker2.set = Ctrl+2
marker3.go = 3
marker3.set = Ctrl+3
marker4.go = 4
marker4.set = Ctrl+4
marker5.go = 5
marker5.set = Ctrl+5
target.next = Tab
target.prev = Shift+Tab
target.useful = Ctrl+Tab
target.useful_prev = Ctrl+Shift+Tab
target.examine = Slash
units.here = Q
units.here_back = Shift+Q
units.map = Ctrl+Q
units.map_back = Ctrl+Shift+Q
buildings.production = W
buildings.production_back = Shift+W
buildings.idle = Alt+W
buildings.idle_back = Alt+Shift+W
buildings.all = Ctrl+W
buildings.all_back = Ctrl+Shift+W
workers.next = E
workers.back = Shift+E
workers.idle = Alt+E, Apostrophe
workers.idle_back = Alt+Shift+E, Shift+Apostrophe
workers.all = Ctrl+E, Ctrl+D
workers.all_idle = Ctrl+Alt+E, Ctrl+Alt+D, Ctrl+Apostrophe
workers.report = Ctrl+Shift+E
workers.square = D
workers.square_idle = Alt+D
soldiers.square = S
soldiers.all = Ctrl+S
units.square_both = Shift+S, Alt+S
units.all_both = Ctrl+Shift+S, Ctrl+Alt+S
units.same_type = 1
units.same_type_map = Ctrl+1
units.nobody = 0
kind1.one = R
kind1.back = Shift+R
kind1.map = Ctrl+R, Ctrl+F
kind1.types_map = Ctrl+Shift+R
kind1.square = F
kind1.types_square = Shift+F
kind2.one = T
kind2.back = Shift+T
kind2.map = Ctrl+T, Ctrl+G
kind2.types_map = Ctrl+Shift+T
kind2.square = G
kind2.types_square = Shift+G
kind3.one = Y
kind3.back = Shift+Y
kind3.map = Ctrl+Y, Ctrl+H
kind3.types_map = Ctrl+Shift+Y
kind3.square = H
kind3.types_square = Shift+H
kind4.one = U
kind4.back = Shift+U
kind4.map = Ctrl+U, Ctrl+J
kind4.types_map = Ctrl+Shift+U
kind4.square = J
kind4.types_square = Shift+J
kind5.one = I
kind5.back = Shift+I
kind5.map = Ctrl+I, Ctrl+K
kind5.types_map = Ctrl+Shift+I
kind5.square = K
kind5.types_square = Shift+K
kind6.one = O
kind6.back = Shift+O
kind6.map = Ctrl+O, Ctrl+L
kind6.types_map = Ctrl+Shift+O
kind6.square = L
kind6.types_square = Shift+L
kind7.one = P
kind7.back = Shift+P
kind7.map = Ctrl+P, Ctrl+Semicolon
kind7.types_map = Ctrl+Shift+P
kind7.square = Semicolon
kind7.types_square = Shift+Semicolon
group6.recall = 6
group6.set = Ctrl+6
group6.add = Shift+6
group7.recall = 7
group7.set = Ctrl+7
group7.add = Shift+7
group8.recall = 8
group8.set = Ctrl+8
group8.add = Shift+8
group9.recall = 9
group9.set = Ctrl+9
group9.add = Shift+9
order.next = A
order.prev = Shift+A
order.go = Enter
order.queue = Shift+Enter
order.default = Backspace
order.default_queue = Shift+Backspace
order.repeat = Alt+G
order.repeat_queue = Shift+Alt+G
order.rechoose = Alt+R
build.find = B
build.find_home = Shift+B
build.here = N
build.layer = Ctrl+N
rally.set = M
rally.go = Shift+M
rally.clear = Ctrl+Shift+M
info.minerals = Z
info.gas = X
info.supply = C
info.health = V
info.status_follow = Space
info.help = F1
info.repeat = F2, F6
info.previous = F5, Shift+F2
info.time = F3
info.production = F4
info.map = F9
info.enemies = Shift+F9
info.mission = Ctrl+F9
settings.volume_up = Home, Keypad Plus
settings.volume_down = End, Keypad Minus
settings.faster = Ctrl+Equals
settings.slower = Ctrl+Minus
settings.pause = Pause
settings.speech = F12
settings.language = Ctrl+F12
settings.sounds = Ctrl+M
settings.missing_translations = Ctrl+Shift+F12

[classic]
classic.toggle_mode = Tab
classic.mode_navigate = C
classic.mode_select = X
classic.home = Home
classic.last_alert = J
classic.cycle_filter = W
classic.bookmark1.go = T
classic.bookmark1.set = Ctrl+T
classic.bookmark2.go = Y
classic.bookmark2.set = Ctrl+Y
classic.bookmark3.go = U
classic.bookmark3.set = Ctrl+U
classic.clear_selection = Backspace
classic.group0.recall = 0
classic.group0.set = Ctrl+0
classic.group0.add = Shift+0
classic.group1.recall = 1
classic.group1.set = Ctrl+1
classic.group1.add = Shift+1
classic.group2.recall = 2
classic.group2.set = Ctrl+2
classic.group2.add = Shift+2
classic.group3.recall = 3
classic.group3.set = Ctrl+3
classic.group3.add = Shift+3
classic.group4.recall = 4
classic.group4.set = Ctrl+4
classic.group4.add = Shift+4
classic.group5.recall = 5
classic.group5.set = Ctrl+5
classic.group5.add = Shift+5
classic.group6.recall = 6
classic.group6.set = Ctrl+6
classic.group6.add = Shift+6
classic.group7.recall = 7
classic.group7.set = Ctrl+7
classic.group7.add = Shift+7
classic.group8.recall = 8
classic.group8.set = Ctrl+8
classic.group8.add = Shift+8
classic.group9.recall = 9
classic.group9.set = Ctrl+9
classic.group9.add = Shift+9
classic.action_menu = Enter
classic.build_menu = B
classic.production_menu = F
classic.cmd.attack = A
classic.cmd.attack_queue = Shift+A
classic.cmd.move = M
classic.cmd.move_queue = Shift+M
classic.cmd.stop = S
classic.cmd.stop_queue = Shift+S
classic.cmd.patrol = P
classic.cmd.patrol_queue = Shift+P
classic.cmd.smart = G
classic.cmd.smart_queue = Shift+G
classic.cmd.hold = D
classic.cmd.hold_queue = Shift+D
classic.help = F1, H
classic.repeat = F2
classic.previous = Shift+F2
classic.resources = R
classic.production = Q
classic.enemies = E
classic.location = L
classic.describe = I
classic.selection = V
classic.pause = Pause, Ctrl+Enter
classic.faster = Ctrl+Equals, Ctrl+Keypad Plus
classic.slower = Ctrl+Minus, Ctrl+Keypad Minus
classic.volume_up = Ctrl+Page Up
classic.volume_down = Ctrl+Page Down
classic.speech = F12
classic.language = Ctrl+L
classic.missing_translations = Ctrl+G
classic.sounds = Ctrl+M
classic.coords = Ctrl+K

[classic.navigate]
nav.north = Up
nav.south = Down
nav.west = Left
nav.east = Right
nav.fast_north = Shift+Up
nav.fast_south = Shift+Down
nav.fast_west = Shift+Left
nav.fast_east = Shift+Right
nav.jump_north = Ctrl+Up
nav.jump_south = Ctrl+Down
nav.jump_west = Ctrl+Left
nav.jump_east = Ctrl+Right
nav.select_unit = Space
nav.select_same_type = Ctrl+Space
nav.cycle_unit_next = N
nav.cycle_unit_prev = Shift+N
nav.filter_prev = Page Up
nav.filter_next = Page Down

[classic.select]
select.prev_category = Left
select.next_category = Right
select.prev_unit = Up
select.next_unit = Down
select.toggle_unit = Space
select.add_category = Ctrl+A

[quick.triggers]
layer.actions = Alt+A
layer.produce = Alt+N
layer.build = Alt+B
layer.build_advanced = Alt+V

[quick.actions]
act.move = M
act.attack = A
act.patrol = P
act.hold = H
act.stop = S
act.smart = G
act.return_cargo = C
act.repair = R
act.siege = O
act.unsiege = O
act.burrow = U
act.unburrow = U
act.cloak = C
act.decloak = C
act.lift = L
act.land = L
act.rally = R
act.load_target = L
act.load_here = K
act.unload_all = U
act.unload_from = U
act.unload_there = D
act.get_in = B
act.cancel = X
tech.Stim_Packs = T
tech.Lockdown = L
tech.Nuclear_Strike = N
tech.Spider_Mines = I
tech.Scanner_Sweep = W
tech.Defensive_Matrix = D
tech.EMP_Shockwave = E
tech.Irradiate = I
tech.Yamato_Gun = Y
tech.Restoration = R
tech.Optical_Flare = F
tech.Healing = E
tech.Infestation = I
tech.Spawn_Broodlings = B
tech.Dark_Swarm = W
tech.Plague = L
tech.Consume = C
tech.Ensnare = E
tech.Parasite = R
tech.Psionic_Storm = T
tech.Hallucination = L
tech.Archon_Warp = R
tech.Dark_Archon_Meld = R
tech.Feedback = F
tech.Mind_Control = C
tech.Maelstrom = E
tech.Recall = R
tech.Stasis_Field = T
tech.Disruption_Web = D

[quick.produce]
# Terran
train.Terran_SCV = S
addon.Terran_Comsat_Station = C
addon.Terran_Nuclear_Silo = N
train.Terran_Nuclear_Missile = N
train.Terran_Marine = M
train.Terran_Firebat = F
train.Terran_Medic = C
train.Terran_Ghost = G
train.Terran_Vulture = V
train.Terran_Siege_Tank_Tank_Mode = T
train.Terran_Goliath = G
addon.Terran_Machine_Shop = C
train.Terran_Wraith = W
train.Terran_Dropship = D
train.Terran_Science_Vessel = V
train.Terran_Battlecruiser = B
train.Terran_Valkyrie = Y
addon.Terran_Control_Tower = C
addon.Terran_Covert_Ops = C
addon.Terran_Physics_Lab = P
research.EMP_Shockwave = E
research.Irradiate = I
upgrade.Titan_Reactor = T
upgrade.U_238_Shells = U
research.Stim_Packs = T
research.Restoration = R
research.Optical_Flare = F
upgrade.Caduceus_Reactor = D
upgrade.Terran_Infantry_Weapons = W
upgrade.Terran_Infantry_Armor = A
upgrade.Terran_Vehicle_Weapons = W
upgrade.Terran_Vehicle_Plating = P
upgrade.Terran_Ship_Weapons = S
upgrade.Terran_Ship_Plating = H
upgrade.Ion_Thrusters = I
research.Spider_Mines = M
research.Tank_Siege_Mode = S
upgrade.Charon_Boosters = C
research.Cloaking_Field = C
upgrade.Apollo_Reactor = A
research.Lockdown = L
research.Personnel_Cloaking = C
upgrade.Ocular_Implants = O
upgrade.Moebius_Reactor = M
research.Yamato_Gun = Y
upgrade.Colossus_Reactor = C

# Zerg
train.Zerg_Drone = D
train.Zerg_Zergling = Z
train.Zerg_Overlord = O
train.Zerg_Hydralisk = H
train.Zerg_Mutalisk = M
train.Zerg_Scourge = S
train.Zerg_Queen = Q
train.Zerg_Ultralisk = U
train.Zerg_Defiler = F
morph.Zerg_Lair = L
morph.Zerg_Hive = V
research.Burrowing = B
upgrade.Ventral_Sacs = T
upgrade.Antennae = A
upgrade.Pneumatized_Carapace = P
morph.Zerg_Sunken_Colony = U
morph.Zerg_Spore_Colony = S
upgrade.Metabolic_Boost = M
upgrade.Adrenal_Glands = A
upgrade.Zerg_Melee_Attacks = M
upgrade.Zerg_Missile_Attacks = A
upgrade.Zerg_Carapace = C
upgrade.Muscular_Augments = M
upgrade.Grooved_Spines = G
research.Lurker_Aspect = L
upgrade.Zerg_Flyer_Attacks = A
upgrade.Zerg_Flyer_Carapace = C
morph.Zerg_Greater_Spire = G
research.Spawn_Broodlings = B
research.Ensnare = E
upgrade.Gamete_Meiosis = G
upgrade.Anabolic_Synthesis = A
upgrade.Chitinous_Plating = C
research.Plague = G
research.Consume = C
upgrade.Metasynaptic_Node = M
morph.Zerg_Lurker = L
morph.Zerg_Guardian = G
morph.Zerg_Devourer = D
train.Zerg_Infested_Terran = I

# Protoss
train.Protoss_Probe = P
train.Protoss_Zealot = Z
train.Protoss_Dragoon = D
train.Protoss_High_Templar = T
train.Protoss_Dark_Templar = K
train.Protoss_Shuttle = S
train.Protoss_Reaver = V
train.Protoss_Observer = O
train.Protoss_Scout = S
train.Protoss_Carrier = C
train.Protoss_Arbiter = A
train.Protoss_Corsair = O
train.Protoss_Interceptor = I
train.Protoss_Scarab = R
upgrade.Protoss_Ground_Weapons = W
upgrade.Protoss_Ground_Armor = A
upgrade.Protoss_Plasma_Shields = S
upgrade.Protoss_Air_Weapons = W
upgrade.Protoss_Air_Armor = P
upgrade.Singularity_Charge = S
upgrade.Leg_Enhancements = L
upgrade.Scarab_Damage = S
upgrade.Reaver_Capacity = C
upgrade.Gravitic_Drive = G
upgrade.Gravitic_Boosters = G
upgrade.Sensor_Array = S
upgrade.Apial_Sensors = A
upgrade.Gravitic_Thrusters = G
upgrade.Carrier_Capacity = C
research.Disruption_Web = D
upgrade.Argus_Jewel = J
research.Psionic_Storm = P
research.Hallucination = H
upgrade.Khaydarin_Amulet = K
research.Mind_Control = M
research.Maelstrom = E
upgrade.Argus_Talisman = T
research.Recall = R
research.Stasis_Field = S
upgrade.Khaydarin_Core = K

[quick.build]
# Terran basic
build.Terran_Command_Center = C
build.Terran_Supply_Depot = S
build.Terran_Refinery = R
build.Terran_Barracks = B
build.Terran_Engineering_Bay = E
build.Terran_Missile_Turret = T
build.Terran_Academy = A
build.Terran_Bunker = U
# Zerg basic
build.Zerg_Hatchery = H
build.Zerg_Creep_Colony = C
build.Zerg_Extractor = E
build.Zerg_Spawning_Pool = S
build.Zerg_Evolution_Chamber = V
build.Zerg_Hydralisk_Den = D
# Protoss basic
build.Protoss_Nexus = N
build.Protoss_Pylon = P
build.Protoss_Assimilator = A
build.Protoss_Gateway = G
build.Protoss_Forge = F
build.Protoss_Photon_Cannon = C
build.Protoss_Cybernetics_Core = Y
build.Protoss_Shield_Battery = B

[quick.build_advanced]
# Terran advanced
build.Terran_Factory = F
build.Terran_Starport = S
build.Terran_Science_Facility = I
build.Terran_Armory = A
# Zerg advanced
build.Zerg_Spire = S
build.Zerg_Queens_Nest = Q
build.Zerg_Nydus_Canal = N
build.Zerg_Ultralisk_Cavern = U
build.Zerg_Defiler_Mound = D
# Protoss advanced
build.Protoss_Robotics_Facility = R
build.Protoss_Stargate = S
build.Protoss_Citadel_of_Adun = C
build.Protoss_Robotics_Support_Bay = B
build.Protoss_Fleet_Beacon = F
build.Protoss_Templar_Archives = T
build.Protoss_Observatory = O
build.Protoss_Arbiter_Tribunal = A
)";

constexpr const char* kUserKeysTemplate = R"(# BlindCraft - your own keys for @LANG@
#
# These keys are for this language only: each language has its own file in
# this folder, so changing keys while playing in one language leaves the
# others alone. The Key bindings menu (F10, Settings) shows and changes the
# same keys and rewrites this file when you change one there, so comments
# you add here may be lost.
#
# Only keys that differ from the standard ones are listed. See
# keymaps/en.keys (and keymaps/<your language>.keys) for every section and
# action name. Separate alternatives with commas, for example Shift+S, Alt+S.
# An override replaces the entire list; "none" leaves an action without a key.
#
# [rts] is the Sound RTS controls; [classic], [classic.navigate] and
# [classic.select] are the Classic controls; [quick.triggers] opens the quick
# layers; [quick.actions], [quick.produce], [quick.build] and
# [quick.build_advanced] are the keys inside each layer (one letter can mean
# different things for different races).
#
# Example (remove the leading '#'):
#
# [rts]
# units.here = Ctrl+Q
#
# [quick.produce]
# train.Terran_Marine = M
)";

}  // namespace

const char* quickLayerContext(QuickLayer layer) {
  switch (layer) {
    case QuickLayer::Actions: return "quick.actions";
    case QuickLayer::Produce: return "quick.produce";
    case QuickLayer::Build: return "quick.build";
    case QuickLayer::BuildAdvanced: return "quick.build_advanced";
    case QuickLayer::None: break;
  }
  return "";
}

QuickLayer quickLayerFromTriggerId(const std::string& actionId) {
  const std::string id = toLower(trim(actionId));
  if (id == "layer.actions") return QuickLayer::Actions;
  if (id == "layer.produce") return QuickLayer::Produce;
  if (id == "layer.build") return QuickLayer::Build;
  if (id == "layer.build_advanced") return QuickLayer::BuildAdvanced;
  return QuickLayer::None;
}

bool KeyMap::isValidLangCode(const std::string& code) {
  if (code.empty() || code.size() > 16) return false;
  for (char ch : code) {
    const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
    if (!ok) return false;
  }
  return true;
}

void KeyMap::clear() { contexts_.clear(); }

void KeyMap::loadDefaults() {
  clear();
  parse(kDefaultKeyMapText);
}

void KeyMap::bind(const std::string& context, const std::string& actionId, const KeyCombo& combo) {
  if (combo.vk) setKeys(context, actionId, {combo});
}

void KeyMap::replaceKey(const std::string& context, const std::string& actionId,
                        std::optional<KeyCombo> oldKey, std::optional<KeyCombo> newKey) {
  if (oldKey == newKey || (newKey && !newKey->vk)) return;
  auto keys = keysFor(context, actionId);
  const bool alreadyBound = newKey && std::find(keys.begin(), keys.end(), *newKey) != keys.end();
  if (oldKey) {
    const auto it = std::find(keys.begin(), keys.end(), *oldKey);
    if (it == keys.end()) return;
    if (newKey && !alreadyBound) *it = *newKey;
    else keys.erase(it);
  } else if (newKey && !alreadyBound) {
    keys.push_back(*newKey);
  } else {
    return;
  }
  setKeys(context, actionId, keys);
}

namespace {
std::vector<const char*> coexistingContexts(const std::string& ctx) {
  if (ctx == kContextRts || ctx == kContextQuickTriggers) return {kContextRts, kContextQuickTriggers};
  if (ctx == kContextClassic) return {kContextClassic, kContextClassicNavigate, kContextClassicSelect};
  if (ctx == kContextClassicNavigate) return {kContextClassicNavigate, kContextClassic};
  if (ctx == kContextClassicSelect) return {kContextClassicSelect, kContextClassic};
  return {};  // Quick orders intentionally share keys.
}
}  // namespace

std::vector<KeyMap::DisplacedKey> KeyMap::rebind(const std::string& context, const std::string& action,
                                               std::optional<KeyCombo> oldKey, const KeyCombo& newKey) {
  const auto ctx = toLower(trim(context)), id = toLower(trim(action));
  const auto own = keysFor(ctx, id);
  if (ctx.empty() || id.empty() || !newKey.vk || std::find(own.begin(), own.end(), newKey) != own.end() ||
      (oldKey && std::find(own.begin(), own.end(), *oldKey) == own.end())) return {};
  std::vector<DisplacedKey> displaced;
  for (const auto* c : coexistingContexts(ctx)) {
    const auto actions = actionsFor(c, newKey);
    for (auto a = actions.rbegin(); a != actions.rend(); ++a) displaced.push_back({c, *a, false});
  }
  replaceKey(ctx, id, oldKey, newKey);
  for (auto& d : displaced) {
    d.swapped = oldKey.has_value();
    if (oldKey) {
      for (const auto* c : coexistingContexts(d.context)) {
        for (const auto& occupant : actionsFor(c, *oldKey)) {
          if (d.context != c || d.action != occupant) d.swapped = false;
        }
      }
    }
    // Each successful move reserves the old chord for later candidates.
    replaceKey(d.context, d.action, newKey, d.swapped ? oldKey : std::nullopt);
  }
  return displaced;
}

bool KeyMap::migrateLegacyRts(const std::string& text, const KeyMap& base, const ActionKeys& personal) {
  KeyMap defaults;
  defaults.loadDefaults();
  std::map<uint32_t, std::string> actionAt;
  for (const auto* info : actionsInContext(kContextRts)) {
    if (const auto key = defaults.keyFor(kContextRts, info->configKey)) {
      const auto result = actionAt.emplace(key->code(), info->configKey);
      if (!result.second) result.first->second.clear();  // ambiguous canonical target
    }
  }
  std::map<uint32_t, uint32_t> remaps;
  std::set<uint32_t> affected;
  for (size_t pos = 0; pos < text.size();) {
    const auto end = text.find(';', pos);
    const auto pair = trim(text.substr(pos, end == std::string::npos ? end : end - pos));
    pos = end == std::string::npos ? text.size() : end + 1;
    if (pair.empty()) continue;
    const auto eq = pair.rfind('=');
    KeyCombo from, to;
    if (eq == std::string::npos || !KeyCombo::parse(pair.substr(0, eq), from) ||
        !KeyCombo::parse(pair.substr(eq + 1), to) || isReservedSystemKey(from)) return false;
    if (from == to) continue;
    const auto target = actionAt.find(to.code());
    if (target == actionAt.end() || target->second.empty() || !remaps.emplace(from.code(), to.code()).second) return false;
    affected.insert(to.code());
    if (const auto source = actionAt.find(from.code()); source != actionAt.end()) {
      if (source->second.empty()) return false;
      affected.insert(from.code());
    }
  }
  KeyMap staged = *this;
  for (const auto code : affected) {
    const auto& id = actionAt.at(code);
    auto aliases = base.keysFor(kContextRts, id);
    if (!aliases.empty()) aliases.erase(aliases.begin());
    std::vector<KeyCombo> planned;
    for (const auto& remap : remaps) {
      if (remap.second == code) planned.push_back(KeyCombo::fromCode(remap.first));
    }
    for (const auto& key : aliases) {
      if (std::find(planned.begin(), planned.end(), key) == planned.end()) planned.push_back(key);
    }
    if (planned == keysFor(kContextRts, id)) continue;  // retry after writing keys but not settings
    if (personal.count({kContextRts, id})) return false;
    staged.setKeys(kContextRts, id, planned);
  }
  for (const auto& remap : remaps) {
    const auto key = KeyCombo::fromCode(remap.first);
    const auto actions = staged.actionsFor(kContextRts, key);
    if (actions.size() != 1 || actions.front() != actionAt.at(remap.second) ||
        !staged.actionsFor(kContextQuickTriggers, key).empty()) return false;
  }
  // Reassigning a primary reorders its aliases too; don't shadow an unrelated personal shortcut.
  for (const auto& p : personal) {
    if (p.first != kContextRts && p.first != kContextQuickTriggers) continue;
    for (const auto& key : keysFor(p.first, p.second)) {
      const auto before = actionsFor(p.first, key), after = staged.actionsFor(p.first, key);
      if (!before.empty() && before.back() == p.second && (after.empty() || after.back() != p.second)) return false;
    }
  }
  *this = std::move(staged);
  return true;
}

QuickMatch matchQuickOrder(const std::vector<std::string>& wanted, const std::vector<std::string>& available) {
  QuickMatch result{available.size(), false};
  for (size_t i = 0; i < available.size(); ++i) {
    if (available[i].empty() || std::find(wanted.begin(), wanted.end(), available[i]) == wanted.end()) continue;
    if (result.index == available.size()) result.index = i;
    else if (available[i] != available[result.index]) return {available.size(), true};
  }
  return result;
}

void KeyMap::setKeys(const std::string& context, const std::string& actionId,
                     const std::vector<KeyCombo>& keys) {
  const std::string ctx = toLower(trim(context));
  const std::string id = toLower(trim(actionId));
  if (ctx.empty() || id.empty()) return;

  // Remove the old reverse entries before applying a cascade override.
  unbind(ctx, id);

  // Filter out invalid (vk == 0) and duplicate shortcuts defensively so the
  // forward and reverse maps always preserve a 1-to-1 invariant.
  std::vector<KeyCombo> clean;
  clean.reserve(keys.size());
  for (const KeyCombo& key : keys) {
    if (!key.vk) continue;
    if (std::find(clean.begin(), clean.end(), key) == clean.end()) clean.push_back(key);
  }
  if (clean.empty()) return;

  ContextBindings& cb = contexts_[ctx];
  for (const KeyCombo& key : clean) cb.codeToActions[key.code()].push_back(id);
  cb.actionToKeys[id] = std::move(clean);
  cb.assignmentOrder.push_back(id);
}

void KeyMap::unbind(const std::string& context, const std::string& actionId) {
  const std::string ctx = toLower(trim(context));
  const std::string id = toLower(trim(actionId));
  auto ctxIt = contexts_.find(ctx);
  if (ctxIt == contexts_.end()) return;

  ContextBindings& cb = ctxIt->second;
  auto actIt = cb.actionToKeys.find(id);
  if (actIt == cb.actionToKeys.end()) return;
  for (const KeyCombo& oldKey : actIt->second) {
    auto codeIt = cb.codeToActions.find(oldKey.code());
    if (codeIt == cb.codeToActions.end()) continue;
    auto& list = codeIt->second;
    list.erase(std::remove(list.begin(), list.end(), id), list.end());
    if (list.empty()) cb.codeToActions.erase(codeIt);
  }
  cb.actionToKeys.erase(actIt);
  auto& order = cb.assignmentOrder;
  order.erase(std::remove(order.begin(), order.end(), id), order.end());
}

size_t KeyMap::parse(const std::string& textIn, ActionKeys* specified) {
  std::string text = textIn;
  if (startsWith(text, "\xEF\xBB\xBF")) text.erase(0, 3);  // strip UTF-8 BOM

  std::istringstream in(text);
  std::string line;
  std::string currentContext;
  size_t applied = 0;

  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::string t = trim(line);
    if (t.empty() || t[0] == '#' || t[0] == ';') continue;

    if (t.front() == '[') {
      const size_t close = t.find(']');
      if (close != std::string::npos) currentContext = toLower(trim(t.substr(1, close - 1)));
      continue;
    }

    if (currentContext.empty()) continue;
    const size_t eq = t.find('=');
    if (eq == std::string::npos || eq == 0) continue;

    const std::string actionId = toLower(trim(t.substr(0, eq)));
    const std::string value = trim(t.substr(eq + 1));
    if (actionId.empty()) continue;

    if (value.empty() || toLower(value) == "none") {
      unbind(currentContext, actionId);
      if (specified) specified->emplace(currentContext, actionId);
      ++applied;
      continue;
    }

    std::vector<KeyCombo> keys;
    for (size_t pos = 0;;) {
      const size_t end = value.find(',', pos);
      const std::string name = trim(value.substr(pos, end == std::string::npos ? end : end - pos));
      KeyCombo combo;
      if (name.empty() || !KeyCombo::parse(name, combo)) {
        keys.clear();  // Ignore malformed lists without discarding the previous binding.
        break;
      }
      if (std::find(keys.begin(), keys.end(), combo) == keys.end()) keys.push_back(combo);
      if (end == std::string::npos) break;
      pos = end + 1;
    }
    if (!keys.empty()) {
      setKeys(currentContext, actionId, keys);
      if (specified) specified->emplace(currentContext, actionId);
      ++applied;
    }
  }
  return applied;
}

KeyMap::FileSnapshot KeyMap::readFile(const std::string& path) {
  if (path.empty()) return {};
  const auto target = pathFromUtf8(path);
  std::error_code ec;
  const auto status = std::filesystem::symlink_status(target, ec);
  if (status.type() == std::filesystem::file_type::not_found &&
      (!ec || ec == std::errc::no_such_file_or_directory)) return {FileSnapshot::Status::Missing, {}};
  if (ec || !std::filesystem::is_regular_file(status)) return {};
  std::ifstream f(target, std::ios::binary);
  if (!f) return {};
  f.seekg(0, std::ios::end);
  const std::streamoff offset = f.tellg();
  if (offset < 0 || offset > static_cast<std::streamoff>(kMaxKeyMapBytes)) return {};
  const auto size = static_cast<std::streamsize>(offset);
  f.seekg(0, std::ios::beg);
  std::string data(static_cast<size_t>(size), '\0');
  if (!f || (size > 0 && !f.read(&data[0], size))) return {};
  if (f.peek() != std::char_traits<char>::eof() || f.bad()) return {};
  return {FileSnapshot::Status::Read, std::move(data)};
}

bool KeyMap::loadFile(const std::string& path) {
  const auto file = readFile(path);
  if (file.status != FileSnapshot::Status::Read) return false;
  parse(file.text);
  return true;
}

void KeyMap::loadCascade(const std::string& keymapsDir, const std::string& langCode,
                         const std::string& userKeysPath, const KeyMap* extraDefaults) {
  // 1. Built-in code defaults.
  loadDefaults();
  if (extraDefaults) merge(*extraDefaults);
  // 2. English preset file.
  if (!keymapsDir.empty()) {
    loadFile(keymapsDir + "/en.keys");
    // 3. Active language preset file (overrides English only where specified).
    if (isValidLangCode(langCode) && toLower(langCode) != "en")
      loadFile(keymapsDir + "/" + langCode + ".keys");
  }
  // 4. User personal overrides (highest priority).
  if (!userKeysPath.empty()) loadFile(userKeysPath);
}

std::vector<std::string> KeyMap::actionsFor(const std::string& context, const KeyCombo& combo) const {
  auto ctxIt = contexts_.find(toLower(trim(context)));
  if (ctxIt == contexts_.end()) return {};
  auto codeIt = ctxIt->second.codeToActions.find(combo.code());
  if (codeIt == ctxIt->second.codeToActions.end()) return {};
  return codeIt->second;
}

const std::vector<KeyCombo>* KeyMap::findKeys(const std::string& context, const std::string& actionId) const {
  auto ctxIt = contexts_.find(toLower(trim(context)));
  if (ctxIt == contexts_.end()) return nullptr;
  auto actIt = ctxIt->second.actionToKeys.find(toLower(trim(actionId)));
  return actIt == ctxIt->second.actionToKeys.end() ? nullptr : &actIt->second;
}

std::optional<KeyCombo> KeyMap::keyFor(const std::string& context, const std::string& actionId) const {
  const auto* keys = findKeys(context, actionId);
  return keys ? std::optional<KeyCombo>(keys->front()) : std::nullopt;
}

std::vector<KeyCombo> KeyMap::keysFor(const std::string& context, const std::string& actionId) const {
  const auto* keys = findKeys(context, actionId);
  return keys ? *keys : std::vector<KeyCombo>{};
}

std::set<std::pair<std::string, std::string>> KeyMap::allActionKeys() const {
  std::set<std::pair<std::string, std::string>> out;
  for (const auto& ctxKv : contexts_)
    for (const auto& actKv : ctxKv.second.actionToKeys) out.emplace(ctxKv.first, actKv.first);
  return out;
}

KeyMap::AltKeyMasks KeyMap::altKeyMasksInContext(const std::string& context) const {
  AltKeyMasks out{};
  auto ctxIt = contexts_.find(toLower(trim(context)));
  if (ctxIt == contexts_.end()) return out;
  for (const auto& kv : ctxIt->second.codeToActions) {
    const KeyCombo k = KeyCombo::fromCode(kv.first);
    if (k.alt && k.vk < out.size()) out[k.vk] |= altModifierBit(k.ctrl, k.shift);
  }
  return out;
}

std::string KeyMap::userFileHeader(const std::string& languageName) {
  std::string t = kUserKeysTemplate;
  const size_t at = t.find("@LANG@");
  if (at != std::string::npos) t.replace(at, 6, languageName.empty() ? std::string("one language") : languageName);
  return t;
}

std::string KeyMap::userKeysFile(const std::string& keysDir, const std::string& langCode) {
  if (keysDir.empty() || !isValidLangCode(langCode)) return "";
  return keysDir + "/" + langCode + ".ini";
}

bool KeyMap::savePersonalFile(const std::string& path, FileSnapshot& loaded, const std::string& text) {
  if (path.empty() || text.size() > kMaxKeyMapBytes || loaded.status == FileSnapshot::Status::Error) return false;
  const auto unchanged = [&] {
    const auto current = readFile(path);
    return current.status == loaded.status && current.text == loaded.text;
  };
  if (!unchanged()) return false;
  const auto target = pathFromUtf8(path);
  std::error_code ec;
  if (target.has_parent_path()) std::filesystem::create_directories(target.parent_path(), ec);
  if (ec) return false;
  auto work = target;
  work += ".writing";
  // Reserve a sibling directory without truncating somebody else's temporary file.
  if (!std::filesystem::create_directory(work, ec)) return false;
  const auto tmp = work / "keys.ini";
  bool written = false;
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (f) {
      f.write(text.data(), static_cast<std::streamsize>(text.size()));
      f.close();
      written = static_cast<bool>(f);
    }
  }
  if (written && unchanged()) {
    std::filesystem::rename(tmp, target, ec);
    written = !ec;
  } else {
    written = false;
  }
  std::filesystem::remove(tmp, ec);
  std::filesystem::remove(work, ec);
  if (written) loaded = {FileSnapshot::Status::Read, text};
  return written;
}

bool KeyMap::writeFile(const std::string& path, const std::string& text) {
  auto loaded = readFile(path);
  return savePersonalFile(path, loaded, text);
}

bool KeyMap::ensureUserKeysFile(const std::string& path, const std::string& languageName) {
  auto loaded = readFile(path);
  return loaded.status == FileSnapshot::Status::Read ||
         savePersonalFile(path, loaded, userFileHeader(languageName));
}

void KeyMap::merge(const KeyMap& other) {
  if (this == &other) return;
  for (const auto& c : other.contexts_)
    for (const auto& id : c.second.assignmentOrder) setKeys(c.first, id, c.second.actionToKeys.at(id));
}

std::vector<std::string> KeyMap::actions(const std::string& context) const {
  std::vector<std::string> out;
  auto it = contexts_.find(toLower(trim(context)));
  if (it == contexts_.end()) return out;
  for (const auto& a : it->second.actionToKeys) out.push_back(a.first);
  return out;  // std::map: already sorted
}

std::string KeyMap::overridesText(const KeyMap& base, const ActionKeys& keep) const {
  std::set<std::string> names;
  for (const auto& c : contexts_) names.insert(c.first);
  for (const auto& c : base.contexts_) names.insert(c.first);
  for (const auto& a : keep) names.insert(a.first);
  std::string out;
  for (const auto& ctx : names) {
    std::set<std::string> changed;
    for (const auto& a : keep) if (a.first == ctx) changed.insert(a.second);
    const auto mine = contexts_.find(ctx), theirs = base.contexts_.find(ctx);
    if (mine != contexts_.end()) {
      for (const auto& a : mine->second.actionToKeys)
        if (a.second != base.keysFor(ctx, a.first)) changed.insert(a.first);
    }
    if (theirs != base.contexts_.end()) {
      for (const auto& a : theirs->second.actionToKeys)
        if (!findKeys(ctx, a.first)) changed.insert(a.first);
    }
    // Unwritten assignments load first from the base. Include all participants
    // of any collision whose order would change. Aliases can connect collisions.
    if (mine != contexts_.end()) {
      bool expanded;
      do {
        expanded = false;
        for (const auto& entry : mine->second.codeToActions) {
          const auto& desired = entry.second;
          if (desired.size() < 2) continue;
          std::vector<std::string> simulated;
          for (const auto& id : base.actionsFor(ctx, KeyCombo::fromCode(entry.first)))
            if (!changed.count(id)) simulated.push_back(id);
          for (const auto& id : desired) if (changed.count(id)) simulated.push_back(id);
          if (simulated != desired)
            for (const auto& id : desired) expanded |= changed.insert(id).second;
        }
      } while (expanded);
    }
    std::string section;
    const auto append = [&](const std::string& id, const std::vector<KeyCombo>& keys) {
      section += id + " = ";
      if (keys.empty()) section += "none";
      for (size_t i = 0; i < keys.size(); ++i) {
        if (i) section += ", ";
        section += keys[i].name();
      }
      section += '\n';
    };
    if (mine != contexts_.end()) {
      for (const auto& id : mine->second.assignmentOrder)
        if (changed.erase(id)) append(id, mine->second.actionToKeys.at(id));
    }
    for (const auto& id : changed) append(id, {});
    if (!section.empty()) out += "\n[" + ctx + "]\n" + section;
  }
  return out;
}

}  // namespace bc
