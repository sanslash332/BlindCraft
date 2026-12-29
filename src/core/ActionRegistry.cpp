// BlindCraft - declarative registry of fixed game actions and contexts.
// SPDX-License-Identifier: MIT
//
// Populates the master table of ActionInfo entries for all fixed actions across
// [rts], [quick.triggers], [classic], [classic.navigate], and [classic.select],
// plus lazy-initialized lookup indices. Virtual keys and reserved-key rules
// belong exclusively to KeyCombo.{h,cpp}.
#include "ActionRegistry.h"

#include <unordered_map>
#include <utility>

#include "Text.h"

namespace bc {

namespace {

// Builds the composite lookup key "<lowercase context>\n<lowercase configKey>".
// Using '\n' as separator prevents ambiguity because INI section and key names
// never contain line breaks.
std::string makeCompositeKey(const std::string& context, const std::string& configKey) {
  std::string out = toLower(context);
  out.push_back('\n');
  out += toLower(configKey);
  return out;
}

// Constructs the canonical action table once. Order matches the logical
// presentation in the F10 -> Key bindings menu.
std::vector<ActionInfo> buildAllActions() {
  using G = ActionUiGroup;
  using A = ActionId;

  // Compact helper to keep each row readable while preserving every field explicitly.
  std::vector<ActionInfo> list;
  list.reserve(260);
  auto add = [&](A id, const char* configKey, const char* context, G group, const char* labelLangKey,
                 const char* labelArg, bool labelArgIsLangKey, bool allowedInReplay, bool breaksFollow,
                 bool showInMenu) {
    list.push_back(ActionInfo{id, configKey, context, group, labelLangKey, labelArg, labelArgIsLangKey,
                              allowedInReplay, breaksFollow, showInMenu});
  };

  // =========================================================================
  // [rts] - Sound RTS controls (149 actions)
  // =========================================================================

  // ---- Map (27 actions) ----
  add(A::RtsMapNorth, "map.north", kContextRts, G::Map, "KB_SQUARE", "DIR_N", true, true, true, true);
  add(A::RtsMapSouth, "map.south", kContextRts, G::Map, "KB_SQUARE", "DIR_S", true, true, true, true);
  add(A::RtsMapWest, "map.west", kContextRts, G::Map, "KB_SQUARE", "DIR_W", true, true, true, true);
  add(A::RtsMapEast, "map.east", kContextRts, G::Map, "KB_SQUARE", "DIR_E", true, true, true, true);
  add(A::RtsMapNorth5, "map.north5", kContextRts, G::Map, "KB_SQUARE5", "DIR_N", true, true, true, true);
  add(A::RtsMapSouth5, "map.south5", kContextRts, G::Map, "KB_SQUARE5", "DIR_S", true, true, true, true);
  add(A::RtsMapWest5, "map.west5", kContextRts, G::Map, "KB_SQUARE5", "DIR_W", true, true, true, true);
  add(A::RtsMapEast5, "map.east5", kContextRts, G::Map, "KB_SQUARE5", "DIR_E", true, true, true, true);
  add(A::RtsSquaresOwnNext, "squares.own_next", kContextRts, G::Map, "KB_YOUR_SQUARES_NEXT", "", false, true, true, true);
  add(A::RtsSquaresOwnPrev, "squares.own_prev", kContextRts, G::Map, "KB_YOUR_SQUARES_PREV", "", false, true, true, true);
  add(A::RtsSquaresEnemyNext, "squares.enemy_next", kContextRts, G::Map, "KB_ENEMY_SQUARES_NEXT", "", false, true, true, true);
  add(A::RtsSquaresEnemyPrev, "squares.enemy_prev", kContextRts, G::Map, "KB_ENEMY_SQUARES_PREV", "", false, true, true, true);
  add(A::RtsSquaresResourcesNext, "squares.resources_next", kContextRts, G::Map, "KB_RES_SQUARES_NEXT", "", false, true, true, true);
  add(A::RtsSquaresResourcesPrev, "squares.resources_prev", kContextRts, G::Map, "KB_RES_SQUARES_PREV", "", false, true, true, true);
  add(A::RtsSquaresUnexploredNext, "squares.unexplored_next", kContextRts, G::Map, "KB_UNEXPLORED_NEXT", "", false, true, true, true);
  add(A::RtsSquaresUnexploredPrev, "squares.unexplored_prev", kContextRts, G::Map, "KB_UNEXPLORED_PREV", "", false, true, true, true);
  add(A::RtsMapZoom, "map.zoom", kContextRts, G::Map, "KB_ZOOM", "", false, true, true, true);
  add(A::RtsMapBase, "map.base", kContextRts, G::Map, "KB_BASE", "", false, true, true, true);
  add(A::RtsMapAlert, "map.alert", kContextRts, G::Map, "KB_ALERT", "", false, true, true, true);
  add(A::RtsMarker2Go, "marker2.go", kContextRts, G::Map, "KB_MARKER_GO", "2", false, true, true, true);
  add(A::RtsMarker2Set, "marker2.set", kContextRts, G::Map, "KB_MARKER_SET", "2", false, true, false, true);
  add(A::RtsMarker3Go, "marker3.go", kContextRts, G::Map, "KB_MARKER_GO", "3", false, true, true, true);
  add(A::RtsMarker3Set, "marker3.set", kContextRts, G::Map, "KB_MARKER_SET", "3", false, true, false, true);
  add(A::RtsMarker4Go, "marker4.go", kContextRts, G::Map, "KB_MARKER_GO", "4", false, true, true, true);
  add(A::RtsMarker4Set, "marker4.set", kContextRts, G::Map, "KB_MARKER_SET", "4", false, true, false, true);
  add(A::RtsMarker5Go, "marker5.go", kContextRts, G::Map, "KB_MARKER_GO", "5", false, true, true, true);
  add(A::RtsMarker5Set, "marker5.set", kContextRts, G::Map, "KB_MARKER_SET", "5", false, true, false, true);

  // ---- Targets (5 actions) ----
  add(A::RtsTargetNext, "target.next", kContextRts, G::Targets, "KB_TARGET_NEXT", "", false, true, true, true);
  add(A::RtsTargetPrev, "target.prev", kContextRts, G::Targets, "KB_TARGET_PREV", "", false, true, true, true);
  add(A::RtsTargetUseful, "target.useful", kContextRts, G::Targets, "KB_TARGET_USEFUL", "", false, true, true, true);
  add(A::RtsTargetUsefulPrev, "target.useful_prev", kContextRts, G::Targets, "KB_TARGET_USEFUL_PREV", "", false, true, true, true);
  add(A::RtsTargetExamine, "target.examine", kContextRts, G::Targets, "KB_EXAMINE", "", false, true, false, true);

  // ---- Units (80 actions) ----
  add(A::RtsUnitsHere, "units.here", kContextRts, G::Units, "KB_Q", "", false, true, false, true);
  add(A::RtsUnitsHereBack, "units.here_back", kContextRts, G::Units, "KB_Q_BACK", "", false, true, false, true);
  add(A::RtsUnitsMap, "units.map", kContextRts, G::Units, "KB_Q_MAP", "", false, true, false, true);
  add(A::RtsUnitsMapBack, "units.map_back", kContextRts, G::Units, "KB_Q_MAP_BACK", "", false, true, false, true);
  add(A::RtsBuildingsProduction, "buildings.production", kContextRts, G::Units, "KB_W", "", false, true, false, true);
  add(A::RtsBuildingsProductionBack, "buildings.production_back", kContextRts, G::Units, "KB_W_BACK", "", false, true, false, true);
  add(A::RtsBuildingsIdle, "buildings.idle", kContextRts, G::Units, "KB_W_IDLE", "", false, true, false, true);
  add(A::RtsBuildingsIdleBack, "buildings.idle_back", kContextRts, G::Units, "KB_W_IDLE_BACK", "", false, true, false, true);
  add(A::RtsBuildingsAll, "buildings.all", kContextRts, G::Units, "KB_W_ALL", "", false, true, false, true);
  add(A::RtsBuildingsAllBack, "buildings.all_back", kContextRts, G::Units, "KB_W_ALL_BACK", "", false, true, false, true);
  add(A::RtsWorkersNext, "workers.next", kContextRts, G::Units, "KB_E", "", false, true, false, true);
  add(A::RtsWorkersBack, "workers.back", kContextRts, G::Units, "KB_E_BACK", "", false, true, false, true);
  add(A::RtsWorkersIdle, "workers.idle", kContextRts, G::Units, "KB_E_IDLE", "", false, true, false, true);
  add(A::RtsWorkersIdleBack, "workers.idle_back", kContextRts, G::Units, "KB_E_IDLE_BACK", "", false, true, false, true);
  add(A::RtsWorkersAll, "workers.all", kContextRts, G::Units, "KB_E_ALL", "", false, true, false, true);
  add(A::RtsWorkersAllIdle, "workers.all_idle", kContextRts, G::Units, "KB_E_ALL_IDLE", "", false, true, false, true);
  add(A::RtsWorkersReport, "workers.report", kContextRts, G::Units, "KB_E_REPORT", "", false, true, false, true);
  add(A::RtsWorkersSquare, "workers.square", kContextRts, G::Units, "KB_D", "", false, true, false, true);
  add(A::RtsWorkersSquareIdle, "workers.square_idle", kContextRts, G::Units, "KB_D_IDLE", "", false, true, false, true);
  add(A::RtsSoldiersSquare, "soldiers.square", kContextRts, G::Units, "KB_S", "", false, true, false, true);
  add(A::RtsSoldiersAll, "soldiers.all", kContextRts, G::Units, "KB_S_ALL", "", false, true, false, true);
  add(A::RtsUnitsSquareBoth, "units.square_both", kContextRts, G::Units, "KB_S_BOTH", "", false, true, false, true);
  add(A::RtsUnitsAllBoth, "units.all_both", kContextRts, G::Units, "KB_S_ALL_BOTH", "", false, true, false, true);
  add(A::RtsUnitsSameType, "units.same_type", kContextRts, G::Units, "KB_SAME_TYPE", "", false, true, false, true);
  add(A::RtsUnitsSameTypeMap, "units.same_type_map", kContextRts, G::Units, "KB_SAME_TYPE_MAP", "", false, true, false, true);
  add(A::RtsUnitsNobody, "units.nobody", kContextRts, G::Units, "KB_NOBODY", "", false, true, false, true);

  // Soldier slots 1..7 (each slot has 6 selection variants).
  add(A::RtsKind1One, "kind1.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_0", true, true, false, true);
  add(A::RtsKind1Back, "kind1.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_0", true, true, false, true);
  add(A::RtsKind1Map, "kind1.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_0", true, true, false, true);
  add(A::RtsKind1TypesMap, "kind1.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_0", true, true, false, true);
  add(A::RtsKind1Square, "kind1.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_0", true, true, false, true);
  add(A::RtsKind1TypesSquare, "kind1.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_0", true, true, false, true);

  add(A::RtsKind2One, "kind2.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_1", true, true, false, true);
  add(A::RtsKind2Back, "kind2.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_1", true, true, false, true);
  add(A::RtsKind2Map, "kind2.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_1", true, true, false, true);
  add(A::RtsKind2TypesMap, "kind2.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_1", true, true, false, true);
  add(A::RtsKind2Square, "kind2.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_1", true, true, false, true);
  add(A::RtsKind2TypesSquare, "kind2.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_1", true, true, false, true);

  add(A::RtsKind3One, "kind3.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_2", true, true, false, true);
  add(A::RtsKind3Back, "kind3.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_2", true, true, false, true);
  add(A::RtsKind3Map, "kind3.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_2", true, true, false, true);
  add(A::RtsKind3TypesMap, "kind3.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_2", true, true, false, true);
  add(A::RtsKind3Square, "kind3.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_2", true, true, false, true);
  add(A::RtsKind3TypesSquare, "kind3.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_2", true, true, false, true);

  add(A::RtsKind4One, "kind4.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_3", true, true, false, true);
  add(A::RtsKind4Back, "kind4.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_3", true, true, false, true);
  add(A::RtsKind4Map, "kind4.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_3", true, true, false, true);
  add(A::RtsKind4TypesMap, "kind4.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_3", true, true, false, true);
  add(A::RtsKind4Square, "kind4.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_3", true, true, false, true);
  add(A::RtsKind4TypesSquare, "kind4.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_3", true, true, false, true);

  add(A::RtsKind5One, "kind5.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_4", true, true, false, true);
  add(A::RtsKind5Back, "kind5.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_4", true, true, false, true);
  add(A::RtsKind5Map, "kind5.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_4", true, true, false, true);
  add(A::RtsKind5TypesMap, "kind5.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_4", true, true, false, true);
  add(A::RtsKind5Square, "kind5.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_4", true, true, false, true);
  add(A::RtsKind5TypesSquare, "kind5.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_4", true, true, false, true);

  add(A::RtsKind6One, "kind6.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_5", true, true, false, true);
  add(A::RtsKind6Back, "kind6.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_5", true, true, false, true);
  add(A::RtsKind6Map, "kind6.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_5", true, true, false, true);
  add(A::RtsKind6TypesMap, "kind6.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_5", true, true, false, true);
  add(A::RtsKind6Square, "kind6.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_5", true, true, false, true);
  add(A::RtsKind6TypesSquare, "kind6.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_5", true, true, false, true);

  add(A::RtsKind7One, "kind7.one", kContextRts, G::Units, "KB_KIND_ONE", "SLOT_6", true, true, false, true);
  add(A::RtsKind7Back, "kind7.back", kContextRts, G::Units, "KB_KIND_ONE_BACK", "SLOT_6", true, true, false, true);
  add(A::RtsKind7Map, "kind7.map", kContextRts, G::Units, "KB_KIND_ALL_MAP", "SLOT_6", true, true, false, true);
  add(A::RtsKind7TypesMap, "kind7.types_map", kContextRts, G::Units, "KB_KIND_TYPE_MAP", "SLOT_6", true, true, false, true);
  add(A::RtsKind7Square, "kind7.square", kContextRts, G::Units, "KB_KIND_ALL_HERE", "SLOT_6", true, true, false, true);
  add(A::RtsKind7TypesSquare, "kind7.types_square", kContextRts, G::Units, "KB_KIND_TYPE_HERE", "SLOT_6", true, true, false, true);

  // Sound RTS control groups 6..9 (2..5 are map markers).
  add(A::RtsGroup6Recall, "group6.recall", kContextRts, G::Units, "KB_GROUP_RECALL", "6", false, true, false, true);
  add(A::RtsGroup6Set, "group6.set", kContextRts, G::Units, "KB_GROUP_SET", "6", false, true, false, true);
  add(A::RtsGroup6Add, "group6.add", kContextRts, G::Units, "KB_GROUP_ADD", "6", false, true, false, true);
  add(A::RtsGroup7Recall, "group7.recall", kContextRts, G::Units, "KB_GROUP_RECALL", "7", false, true, false, true);
  add(A::RtsGroup7Set, "group7.set", kContextRts, G::Units, "KB_GROUP_SET", "7", false, true, false, true);
  add(A::RtsGroup7Add, "group7.add", kContextRts, G::Units, "KB_GROUP_ADD", "7", false, true, false, true);
  add(A::RtsGroup8Recall, "group8.recall", kContextRts, G::Units, "KB_GROUP_RECALL", "8", false, true, false, true);
  add(A::RtsGroup8Set, "group8.set", kContextRts, G::Units, "KB_GROUP_SET", "8", false, true, false, true);
  add(A::RtsGroup8Add, "group8.add", kContextRts, G::Units, "KB_GROUP_ADD", "8", false, true, false, true);
  add(A::RtsGroup9Recall, "group9.recall", kContextRts, G::Units, "KB_GROUP_RECALL", "9", false, true, false, true);
  add(A::RtsGroup9Set, "group9.set", kContextRts, G::Units, "KB_GROUP_SET", "9", false, true, false, true);
  add(A::RtsGroup9Add, "group9.add", kContextRts, G::Units, "KB_GROUP_ADD", "9", false, true, false, true);

  // ---- Orders & building (16 actions) ----
  add(A::RtsOrderNext, "order.next", kContextRts, G::Orders, "KB_ORDER_NEXT", "", false, false, true, true);
  add(A::RtsOrderPrev, "order.prev", kContextRts, G::Orders, "KB_ORDER_PREV", "", false, false, true, true);
  add(A::RtsOrderGo, "order.go", kContextRts, G::Orders, "KB_ORDER_GO", "", false, false, false, true);
  add(A::RtsOrderQueue, "order.queue", kContextRts, G::Orders, "KB_ORDER_QUEUE", "", false, false, false, true);
  add(A::RtsOrderDefault, "order.default", kContextRts, G::Orders, "KB_DEFAULT_ORDER", "", false, false, false, true);
  add(A::RtsOrderDefaultQueue, "order.default_queue", kContextRts, G::Orders, "KB_DEFAULT_QUEUE", "", false, false, false, true);
  add(A::RtsOrderRepeat, "order.repeat", kContextRts, G::Orders, "KB_REPEAT_ORDER", "", false, false, false, true);
  add(A::RtsOrderRepeatQueue, "order.repeat_queue", kContextRts, G::Orders, "KB_REPEAT_ORDER_QUEUE", "", false, false, false, true);
  add(A::RtsOrderRechoose, "order.rechoose", kContextRts, G::Orders, "KB_RECHOOSE_ORDER", "", false, false, false, true);
  add(A::RtsBuildFind, "build.find", kContextRts, G::Orders, "KB_BUILD_FIND", "", false, false, true, true);
  add(A::RtsBuildFindHome, "build.find_home", kContextRts, G::Orders, "KB_BUILD_FIND_HOME", "", false, false, true, true);
  add(A::RtsBuildHere, "build.here", kContextRts, G::Orders, "KB_BUILD_HERE", "", false, true, false, true);
  add(A::RtsBuildLayer, "build.layer", kContextRts, G::Orders, "KB_BUILD_LAYER", "", false, true, false, true);
  add(A::RtsRallySet, "rally.set", kContextRts, G::Orders, "KB_RALLY_SET", "", false, false, false, true);
  add(A::RtsRallyGo, "rally.go", kContextRts, G::Orders, "KB_RALLY_GO", "", false, false, true, true);
  add(A::RtsRallyClear, "rally.clear", kContextRts, G::Orders, "KB_RALLY_CLEAR", "", false, false, false, true);

  // ---- Information (13 actions) ----
  add(A::RtsInfoMinerals, "info.minerals", kContextRts, G::Info, "KB_MINERALS", "", false, true, false, true);
  add(A::RtsInfoGas, "info.gas", kContextRts, G::Info, "KB_GAS", "", false, true, false, true);
  add(A::RtsInfoSupply, "info.supply", kContextRts, G::Info, "KB_SUPPLY", "", false, true, false, true);
  add(A::RtsInfoHealth, "info.health", kContextRts, G::Info, "KB_HEALTH", "", false, true, false, true);
  add(A::RtsInfoStatusFollow, "info.status_follow", kContextRts, G::Info, "KB_STATUS_FOLLOW", "", false, true, false, true);
  add(A::RtsInfoHelp, "info.help", kContextRts, G::Info, "KB_HELP", "", false, true, false, true);
  add(A::RtsInfoRepeat, "info.repeat", kContextRts, G::Info, "KB_REPEAT", "", false, true, false, true);
  add(A::RtsInfoPrevious, "info.previous", kContextRts, G::Info, "KB_PREVIOUS", "", false, true, false, true);
  add(A::RtsInfoTime, "info.time", kContextRts, G::Info, "KB_TIME", "", false, true, false, true);
  add(A::RtsInfoProduction, "info.production", kContextRts, G::Info, "KB_PRODUCTION", "", false, true, false, true);
  add(A::RtsInfoMap, "info.map", kContextRts, G::Info, "KB_MAP_INFO", "", false, true, false, true);
  add(A::RtsInfoEnemies, "info.enemies", kContextRts, G::Info, "KB_ENEMIES", "", false, true, false, true);
  add(A::RtsInfoMission, "info.mission", kContextRts, G::Info, "KB_MISSION", "", false, true, false, true);

  // ---- Settings (9 actions) ----
  add(A::RtsSettingsVolumeUp, "settings.volume_up", kContextRts, G::Settings, "KB_VOLUME_UP", "", false, true, false, true);
  add(A::RtsSettingsVolumeDown, "settings.volume_down", kContextRts, G::Settings, "KB_VOLUME_DOWN", "", false, true, false, true);
  add(A::RtsSettingsFaster, "settings.faster", kContextRts, G::Settings, "KB_FASTER", "", false, true, false, true);
  add(A::RtsSettingsSlower, "settings.slower", kContextRts, G::Settings, "KB_SLOWER", "", false, true, false, true);
  add(A::RtsSettingsPause, "settings.pause", kContextRts, G::Settings, "KB_PAUSE", "", false, true, false, true);
  add(A::RtsSettingsSpeech, "settings.speech", kContextRts, G::Settings, "KB_SPEECH", "", false, true, false, true);
  add(A::RtsSettingsLanguage, "settings.language", kContextRts, G::Settings, "KB_LANGUAGE", "", false, true, false, true);
  add(A::RtsSettingsSounds, "settings.sounds", kContextRts, G::Settings, "KB_SOUNDS", "", false, true, false, true);
  add(A::RtsSettingsMissingTranslations, "settings.missing_translations", kContextRts, G::Settings,
      "KB_MISSING_TRANSLATIONS", "", false, true, false, true);

  // =========================================================================
  // [quick.triggers] - Quick-command layer triggers (4 actions)
  // =========================================================================
  add(A::QuickLayerActions, "layer.actions", kContextQuickTriggers, G::QuickTriggers, "KB_QUICK_TRIGGER",
      "QUICK_LAYER_ACTIONS", true, false, false, true);
  add(A::QuickLayerProduce, "layer.produce", kContextQuickTriggers, G::QuickTriggers, "KB_QUICK_TRIGGER",
      "QUICK_LAYER_PRODUCE", true, false, false, true);
  add(A::QuickLayerBuild, "layer.build", kContextQuickTriggers, G::QuickTriggers, "KB_QUICK_TRIGGER",
      "QUICK_LAYER_BUILD", true, false, false, true);
  add(A::QuickLayerBuildAdvanced, "layer.build_advanced", kContextQuickTriggers, G::QuickTriggers, "KB_QUICK_TRIGGER",
      "QUICK_LAYER_BUILD_ADV", true, false, false, true);

  // =========================================================================
  // [classic] - Global Classic (BlindCraft) controls (77 actions)
  // =========================================================================

  // ---- Map & modes (12 actions) ----
  add(A::ClassicToggleMode, "classic.toggle_mode", kContextClassic, G::Map, "KB_CLASSIC_TOGGLE_MODE", "", false, false, false, true);
  add(A::ClassicModeNavigate, "classic.mode_navigate", kContextClassic, G::Map, "KB_CLASSIC_MODE_NAV", "", false, false, false, true);
  add(A::ClassicModeSelect, "classic.mode_select", kContextClassic, G::Map, "KB_CLASSIC_MODE_SELECT", "", false, false, false, true);
  add(A::ClassicHome, "classic.home", kContextClassic, G::Map, "KB_BASE", "", false, false, false, true);
  add(A::ClassicLastAlert, "classic.last_alert", kContextClassic, G::Map, "KB_ALERT", "", false, true, false, true);
  add(A::ClassicCycleFilter, "classic.cycle_filter", kContextClassic, G::Map, "KB_CLASSIC_FILTER", "", false, true, false, true);
  add(A::ClassicBookmark1Go, "classic.bookmark1.go", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_GO", "1", false, true, false, true);
  add(A::ClassicBookmark1Set, "classic.bookmark1.set", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_SET", "1", false, true, false, true);
  add(A::ClassicBookmark2Go, "classic.bookmark2.go", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_GO", "2", false, true, false, true);
  add(A::ClassicBookmark2Set, "classic.bookmark2.set", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_SET", "2", false, true, false, true);
  add(A::ClassicBookmark3Go, "classic.bookmark3.go", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_GO", "3", false, true, false, true);
  add(A::ClassicBookmark3Set, "classic.bookmark3.set", kContextClassic, G::Map, "KB_CLASSIC_BOOKMARK_SET", "3", false, true, false, true);

  // ---- Units & control groups 0..9 (31 actions) ----
  add(A::ClassicClearSelection, "classic.clear_selection", kContextClassic, G::Units, "KB_NOBODY", "", false, false, false, true);
  add(A::ClassicGroup0Recall, "classic.group0.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "0", false, false, false, true);
  add(A::ClassicGroup0Set, "classic.group0.set", kContextClassic, G::Units, "KB_GROUP_SET", "0", false, false, false, true);
  add(A::ClassicGroup0Add, "classic.group0.add", kContextClassic, G::Units, "KB_GROUP_ADD", "0", false, false, false, true);
  add(A::ClassicGroup1Recall, "classic.group1.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "1", false, false, false, true);
  add(A::ClassicGroup1Set, "classic.group1.set", kContextClassic, G::Units, "KB_GROUP_SET", "1", false, false, false, true);
  add(A::ClassicGroup1Add, "classic.group1.add", kContextClassic, G::Units, "KB_GROUP_ADD", "1", false, false, false, true);
  add(A::ClassicGroup2Recall, "classic.group2.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "2", false, false, false, true);
  add(A::ClassicGroup2Set, "classic.group2.set", kContextClassic, G::Units, "KB_GROUP_SET", "2", false, false, false, true);
  add(A::ClassicGroup2Add, "classic.group2.add", kContextClassic, G::Units, "KB_GROUP_ADD", "2", false, false, false, true);
  add(A::ClassicGroup3Recall, "classic.group3.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "3", false, false, false, true);
  add(A::ClassicGroup3Set, "classic.group3.set", kContextClassic, G::Units, "KB_GROUP_SET", "3", false, false, false, true);
  add(A::ClassicGroup3Add, "classic.group3.add", kContextClassic, G::Units, "KB_GROUP_ADD", "3", false, false, false, true);
  add(A::ClassicGroup4Recall, "classic.group4.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "4", false, false, false, true);
  add(A::ClassicGroup4Set, "classic.group4.set", kContextClassic, G::Units, "KB_GROUP_SET", "4", false, false, false, true);
  add(A::ClassicGroup4Add, "classic.group4.add", kContextClassic, G::Units, "KB_GROUP_ADD", "4", false, false, false, true);
  add(A::ClassicGroup5Recall, "classic.group5.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "5", false, false, false, true);
  add(A::ClassicGroup5Set, "classic.group5.set", kContextClassic, G::Units, "KB_GROUP_SET", "5", false, false, false, true);
  add(A::ClassicGroup5Add, "classic.group5.add", kContextClassic, G::Units, "KB_GROUP_ADD", "5", false, false, false, true);
  add(A::ClassicGroup6Recall, "classic.group6.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "6", false, false, false, true);
  add(A::ClassicGroup6Set, "classic.group6.set", kContextClassic, G::Units, "KB_GROUP_SET", "6", false, false, false, true);
  add(A::ClassicGroup6Add, "classic.group6.add", kContextClassic, G::Units, "KB_GROUP_ADD", "6", false, false, false, true);
  add(A::ClassicGroup7Recall, "classic.group7.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "7", false, false, false, true);
  add(A::ClassicGroup7Set, "classic.group7.set", kContextClassic, G::Units, "KB_GROUP_SET", "7", false, false, false, true);
  add(A::ClassicGroup7Add, "classic.group7.add", kContextClassic, G::Units, "KB_GROUP_ADD", "7", false, false, false, true);
  add(A::ClassicGroup8Recall, "classic.group8.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "8", false, false, false, true);
  add(A::ClassicGroup8Set, "classic.group8.set", kContextClassic, G::Units, "KB_GROUP_SET", "8", false, false, false, true);
  add(A::ClassicGroup8Add, "classic.group8.add", kContextClassic, G::Units, "KB_GROUP_ADD", "8", false, false, false, true);
  add(A::ClassicGroup9Recall, "classic.group9.recall", kContextClassic, G::Units, "KB_GROUP_RECALL", "9", false, false, false, true);
  add(A::ClassicGroup9Set, "classic.group9.set", kContextClassic, G::Units, "KB_GROUP_SET", "9", false, false, false, true);
  add(A::ClassicGroup9Add, "classic.group9.add", kContextClassic, G::Units, "KB_GROUP_ADD", "9", false, false, false, true);

  // ---- Orders & menus (15 actions) ----
  add(A::ClassicActionMenu, "classic.action_menu", kContextClassic, G::Orders, "KB_CLASSIC_ACTION_MENU", "", false, false, false, true);
  add(A::ClassicBuildMenu, "classic.build_menu", kContextClassic, G::Orders, "KB_CLASSIC_BUILD_MENU", "", false, false, false, true);
  add(A::ClassicProductionMenu, "classic.production_menu", kContextClassic, G::Orders, "KB_CLASSIC_PROD_MENU", "", false, false, false, true);
  add(A::ClassicCmdAttack, "classic.cmd.attack", kContextClassic, G::Orders, "ACTION_ATTACK", "", false, false, false, true);
  add(A::ClassicCmdAttackQueue, "classic.cmd.attack_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_ATTACK", true, false, false, true);
  add(A::ClassicCmdMove, "classic.cmd.move", kContextClassic, G::Orders, "ACTION_MOVE", "", false, false, false, true);
  add(A::ClassicCmdMoveQueue, "classic.cmd.move_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_MOVE", true, false, false, true);
  add(A::ClassicCmdStop, "classic.cmd.stop", kContextClassic, G::Orders, "ACTION_STOP", "", false, false, false, true);
  add(A::ClassicCmdStopQueue, "classic.cmd.stop_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_STOP", true, false, false, true);
  add(A::ClassicCmdPatrol, "classic.cmd.patrol", kContextClassic, G::Orders, "ACTION_PATROL", "", false, false, false, true);
  add(A::ClassicCmdPatrolQueue, "classic.cmd.patrol_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_PATROL", true, false, false, true);
  add(A::ClassicCmdSmart, "classic.cmd.smart", kContextClassic, G::Orders, "ACTION_SMART", "", false, false, false, true);
  add(A::ClassicCmdSmartQueue, "classic.cmd.smart_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_SMART", true, false, false, true);
  add(A::ClassicCmdHold, "classic.cmd.hold", kContextClassic, G::Orders, "ACTION_HOLD", "", false, false, false, true);
  add(A::ClassicCmdHoldQueue, "classic.cmd.hold_queue", kContextClassic, G::Orders, "KB_CLASSIC_QUEUE", "ACTION_HOLD", true, false, false, true);

  // ---- Information (9 actions) ----
  add(A::ClassicHelp, "classic.help", kContextClassic, G::Info, "KB_HELP", "", false, true, false, true);
  add(A::ClassicRepeat, "classic.repeat", kContextClassic, G::Info, "KB_REPEAT", "", false, true, false, true);
  add(A::ClassicPrevious, "classic.previous", kContextClassic, G::Info, "KB_PREVIOUS", "", false, true, false, true);
  add(A::ClassicResources, "classic.resources", kContextClassic, G::Info, "KB_CLASSIC_RESOURCES", "", false, false, false, true);
  add(A::ClassicProduction, "classic.production", kContextClassic, G::Info, "KB_PRODUCTION", "", false, false, false, true);
  add(A::ClassicEnemies, "classic.enemies", kContextClassic, G::Info, "KB_ENEMIES", "", false, true, false, true);
  add(A::ClassicLocation, "classic.location", kContextClassic, G::Info, "KB_CLASSIC_LOCATION", "", false, true, false, true);
  add(A::ClassicDescribe, "classic.describe", kContextClassic, G::Info, "KB_CLASSIC_DESCRIBE", "", false, true, false, true);
  add(A::ClassicSelection, "classic.selection", kContextClassic, G::Info, "KB_CLASSIC_SELECTION", "", false, false, false, true);

  // ---- Settings (10 actions) ----
  add(A::ClassicPause, "classic.pause", kContextClassic, G::Settings, "KB_PAUSE", "", false, true, false, true);
  add(A::ClassicFaster, "classic.faster", kContextClassic, G::Settings, "KB_FASTER", "", false, true, false, true);
  add(A::ClassicSlower, "classic.slower", kContextClassic, G::Settings, "KB_SLOWER", "", false, true, false, true);
  add(A::ClassicVolumeUp, "classic.volume_up", kContextClassic, G::Settings, "KB_VOLUME_UP", "", false, true, false, true);
  add(A::ClassicVolumeDown, "classic.volume_down", kContextClassic, G::Settings, "KB_VOLUME_DOWN", "", false, true, false, true);
  add(A::ClassicSpeech, "classic.speech", kContextClassic, G::Settings, "KB_SPEECH", "", false, true, false, true);
  add(A::ClassicLanguage, "classic.language", kContextClassic, G::Settings, "KB_LANGUAGE", "", false, true, false, true);
  add(A::ClassicMissingTranslations, "classic.missing_translations", kContextClassic, G::Settings,
      "KB_MISSING_TRANSLATIONS", "", false, true, false, true);
  add(A::ClassicSounds, "classic.sounds", kContextClassic, G::Settings, "KB_SOUNDS", "", false, true, false, true);
  add(A::ClassicCoords, "classic.coords", kContextClassic, G::Settings, "KB_CLASSIC_COORDS", "", false, true, false, true);

  // =========================================================================
  // [classic.navigate] - Classic Navigate submode (18 actions)
  // =========================================================================
  add(A::ClassicNavNorth, "nav.north", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE", "DIR_N", true, true, false, true);
  add(A::ClassicNavSouth, "nav.south", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE", "DIR_S", true, true, false, true);
  add(A::ClassicNavWest, "nav.west", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE", "DIR_W", true, true, false, true);
  add(A::ClassicNavEast, "nav.east", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE", "DIR_E", true, true, false, true);
  add(A::ClassicNavFastNorth, "nav.fast_north", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE_FAST", "DIR_N", true, true, false, true);
  add(A::ClassicNavFastSouth, "nav.fast_south", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE_FAST", "DIR_S", true, true, false, true);
  add(A::ClassicNavFastWest, "nav.fast_west", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE_FAST", "DIR_W", true, true, false, true);
  add(A::ClassicNavFastEast, "nav.fast_east", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_MOVE_FAST", "DIR_E", true, true, false, true);
  add(A::ClassicNavJumpNorth, "nav.jump_north", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_JUMP", "DIR_N", true, true, false, true);
  add(A::ClassicNavJumpSouth, "nav.jump_south", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_JUMP", "DIR_S", true, true, false, true);
  add(A::ClassicNavJumpWest, "nav.jump_west", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_JUMP", "DIR_W", true, true, false, true);
  add(A::ClassicNavJumpEast, "nav.jump_east", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_JUMP", "DIR_E", true, true, false, true);
  add(A::ClassicNavSelectUnit, "nav.select_unit", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_SELECT_UNIT", "", false, false, false, true);
  add(A::ClassicNavSelectSameType, "nav.select_same_type", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_SELECT_SAME", "", false, false, false, true);
  add(A::ClassicNavCycleUnitNext, "nav.cycle_unit_next", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_CYCLE_UNIT_NEXT", "", false, true, false, true);
  add(A::ClassicNavCycleUnitPrev, "nav.cycle_unit_prev", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_CYCLE_UNIT_PREV", "", false, true, false, true);
  add(A::ClassicNavFilterPrev, "nav.filter_prev", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_FILTER_PREV", "", false, true, false, true);
  add(A::ClassicNavFilterNext, "nav.filter_next", kContextClassicNavigate, G::Navigate, "KB_CLASSIC_FILTER_NEXT", "", false, true, false, true);

  // =========================================================================
  // [classic.select] - Classic Category-Select submode (6 actions)
  // =========================================================================
  add(A::ClassicSelectPrevCategory, "select.prev_category", kContextClassicSelect, G::Select, "KB_CLASSIC_PREV_CAT", "", false, false, false, true);
  add(A::ClassicSelectNextCategory, "select.next_category", kContextClassicSelect, G::Select, "KB_CLASSIC_NEXT_CAT", "", false, false, false, true);
  add(A::ClassicSelectPrevUnit, "select.prev_unit", kContextClassicSelect, G::Select, "KB_CLASSIC_PREV_UNIT", "", false, false, false, true);
  add(A::ClassicSelectNextUnit, "select.next_unit", kContextClassicSelect, G::Select, "KB_CLASSIC_NEXT_UNIT", "", false, false, false, true);
  add(A::ClassicSelectToggleUnit, "select.toggle_unit", kContextClassicSelect, G::Select, "KB_CLASSIC_SELECT_UNIT", "", false, false, false, true);
  add(A::ClassicSelectAddCategory, "select.add_category", kContextClassicSelect, G::Select, "KB_CLASSIC_ADD_CAT", "", false, false, false, true);

  return list;
}

// Holds O(1) lookup indices built once from allActions().
struct RegistryIndices {
  std::unordered_map<uint16_t, const ActionInfo*> byId;
  std::unordered_map<std::string, const ActionInfo*> byKey;
  std::unordered_map<std::string, std::vector<const ActionInfo*>> byContext;

  RegistryIndices() {
    const auto& actions = allActions();
    byId.reserve(actions.size());
    byKey.reserve(actions.size());
    for (const ActionInfo& info : actions) {
      byId.emplace(static_cast<uint16_t>(info.id), &info);
      byKey.emplace(makeCompositeKey(info.context, info.configKey), &info);
      byContext[toLower(info.context)].push_back(&info);
    }
  }
};

const RegistryIndices& indices() {
  static const RegistryIndices kIndices;
  return kIndices;
}

}  // namespace

const std::vector<ActionInfo>& allActions() {
  static const std::vector<ActionInfo> kActions = buildAllActions();
  return kActions;
}

const ActionInfo* actionById(ActionId id) {
  if (id == ActionId::None) return nullptr;
  const auto& map = indices().byId;
  const auto it = map.find(static_cast<uint16_t>(id));
  return it == map.end() ? nullptr : it->second;
}

const ActionInfo* actionByConfigKey(const std::string& context, const std::string& configKey) {
  const auto& map = indices().byKey;
  const auto it = map.find(makeCompositeKey(context, configKey));
  return it == map.end() ? nullptr : it->second;
}

std::vector<const ActionInfo*> actionsInContext(const std::string& context) {
  const auto& map = indices().byContext;
  const auto it = map.find(toLower(context));
  if (it == map.end()) return {};
  return it->second;
}

}  // namespace bc
