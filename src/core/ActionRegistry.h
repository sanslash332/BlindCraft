// BlindCraft - declarative registry of fixed game actions and contexts.
// SPDX-License-Identifier: MIT
//
// Single source of truth for every fixed UI/gameplay action across Sound RTS
// ([rts]), quick-layer triggers ([quick.triggers]), and Classic mode
// ([classic], [classic.navigate], [classic.select]).
//
// Design rationale:
//   - Portable in src/core/ (zero Windows or BWAPI dependencies) so action
//     metadata and lookup tables can be fully unit-tested on any OS without a
//     Windows build.
//   - Dynamic BWAPI command-card orders inside [quick.actions], [quick.produce],
//     [quick.build], and [quick.build_advanced] (~218 unit/tech/upgrade entries)
//     intentionally remain linked via MenuItem::orderId + KeyMap rather than
//     duplicating BWAPI types into ActionId.
//   - Pure action metadata: ActionRegistry owns ONLY action definitions,
//     contexts, UI grouping, and behavioral flags (allowedInReplay,
//     breaksFollow, showInMenu). Physical/virtual keys, modifiers, and
//     reserved-key rules live exclusively in KeyCombo.{h,cpp}.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace bc {

// Official KeyMap context (INI section) names covered by ActionRegistry.
inline constexpr const char* kContextRts = "rts";
inline constexpr const char* kContextQuickTriggers = "quick.triggers";
inline constexpr const char* kContextClassic = "classic";
inline constexpr const char* kContextClassicNavigate = "classic.navigate";
inline constexpr const char* kContextClassicSelect = "classic.select";

// Logical UI page/group used by the F10 -> Key bindings menu to organize
// actions into navigable sections without duplicating action lists.
enum class ActionUiGroup : uint8_t {
  Map = 0,
  Targets,
  Units,
  Orders,
  Info,
  Settings,
  QuickTriggers,
  Navigate,
  Select,
};

// Stable identifier for every fixed, bindable action in BlindCraft.
// `None` (0) represents an invalid/unmatched action so default-initialized
// ActionId values never alias a real gameplay action.
enum class ActionId : uint16_t {
  None = 0,

  // ---- [rts] Map (27 actions) ----
  RtsMapNorth,
  RtsMapSouth,
  RtsMapWest,
  RtsMapEast,
  RtsMapNorth5,
  RtsMapSouth5,
  RtsMapWest5,
  RtsMapEast5,
  RtsSquaresOwnNext,
  RtsSquaresOwnPrev,
  RtsSquaresEnemyNext,
  RtsSquaresEnemyPrev,
  RtsSquaresResourcesNext,
  RtsSquaresResourcesPrev,
  RtsSquaresUnexploredNext,
  RtsSquaresUnexploredPrev,
  RtsMapZoom,
  RtsMapBase,
  RtsMapAlert,
  RtsMarker2Go,
  RtsMarker2Set,
  RtsMarker3Go,
  RtsMarker3Set,
  RtsMarker4Go,
  RtsMarker4Set,
  RtsMarker5Go,
  RtsMarker5Set,

  // ---- [rts] Targets (5 actions) ----
  RtsTargetNext,
  RtsTargetPrev,
  RtsTargetUseful,
  RtsTargetUsefulPrev,
  RtsTargetExamine,

  // ---- [rts] Units (80 actions) ----
  RtsUnitsHere,
  RtsUnitsHereBack,
  RtsUnitsMap,
  RtsUnitsMapBack,
  RtsBuildingsProduction,
  RtsBuildingsProductionBack,
  RtsBuildingsIdle,
  RtsBuildingsIdleBack,
  RtsBuildingsAll,
  RtsBuildingsAllBack,
  RtsWorkersNext,
  RtsWorkersBack,
  RtsWorkersIdle,
  RtsWorkersIdleBack,
  RtsWorkersAll,
  RtsWorkersAllIdle,
  RtsWorkersReport,
  RtsWorkersSquare,
  RtsWorkersSquareIdle,
  RtsSoldiersSquare,
  RtsSoldiersAll,
  RtsUnitsSquareBoth,
  RtsUnitsAllBoth,
  RtsUnitsSameType,
  RtsUnitsSameTypeMap,
  RtsUnitsNobody,
  RtsKind1One,
  RtsKind1Back,
  RtsKind1Map,
  RtsKind1TypesMap,
  RtsKind1Square,
  RtsKind1TypesSquare,
  RtsKind2One,
  RtsKind2Back,
  RtsKind2Map,
  RtsKind2TypesMap,
  RtsKind2Square,
  RtsKind2TypesSquare,
  RtsKind3One,
  RtsKind3Back,
  RtsKind3Map,
  RtsKind3TypesMap,
  RtsKind3Square,
  RtsKind3TypesSquare,
  RtsKind4One,
  RtsKind4Back,
  RtsKind4Map,
  RtsKind4TypesMap,
  RtsKind4Square,
  RtsKind4TypesSquare,
  RtsKind5One,
  RtsKind5Back,
  RtsKind5Map,
  RtsKind5TypesMap,
  RtsKind5Square,
  RtsKind5TypesSquare,
  RtsKind6One,
  RtsKind6Back,
  RtsKind6Map,
  RtsKind6TypesMap,
  RtsKind6Square,
  RtsKind6TypesSquare,
  RtsKind7One,
  RtsKind7Back,
  RtsKind7Map,
  RtsKind7TypesMap,
  RtsKind7Square,
  RtsKind7TypesSquare,
  RtsGroup6Recall,
  RtsGroup6Set,
  RtsGroup6Add,
  RtsGroup7Recall,
  RtsGroup7Set,
  RtsGroup7Add,
  RtsGroup8Recall,
  RtsGroup8Set,
  RtsGroup8Add,
  RtsGroup9Recall,
  RtsGroup9Set,
  RtsGroup9Add,

  // ---- [rts] Orders & building (16 actions) ----
  RtsOrderNext,
  RtsOrderPrev,
  RtsOrderGo,
  RtsOrderQueue,
  RtsOrderDefault,
  RtsOrderDefaultQueue,
  RtsOrderRepeat,
  RtsOrderRepeatQueue,
  RtsOrderRechoose,
  RtsBuildFind,
  RtsBuildFindHome,
  RtsBuildHere,
  RtsBuildLayer,
  RtsRallySet,
  RtsRallyGo,
  RtsRallyClear,

  // ---- [rts] Information (13 actions) ----
  RtsInfoMinerals,
  RtsInfoGas,
  RtsInfoSupply,
  RtsInfoHealth,
  RtsInfoStatusFollow,
  RtsInfoHelp,
  RtsInfoRepeat,
  RtsInfoPrevious,
  RtsInfoTime,
  RtsInfoProduction,
  RtsInfoMap,
  RtsInfoEnemies,
  RtsInfoMission,

  // ---- [rts] Settings (9 actions) ----
  RtsSettingsVolumeUp,
  RtsSettingsVolumeDown,
  RtsSettingsFaster,
  RtsSettingsSlower,
  RtsSettingsPause,
  RtsSettingsSpeech,
  RtsSettingsLanguage,
  RtsSettingsSounds,
  RtsSettingsMissingTranslations,

  // ---- [quick.triggers] Quick-command layer triggers (4 actions) ----
  QuickLayerActions,
  QuickLayerProduce,
  QuickLayerBuild,
  QuickLayerBuildAdvanced,

  // ---- [classic] Global Classic actions (77 actions) ----
  ClassicToggleMode,
  ClassicModeNavigate,
  ClassicModeSelect,
  ClassicHome,
  ClassicLastAlert,
  ClassicCycleFilter,
  ClassicBookmark1Go,
  ClassicBookmark1Set,
  ClassicBookmark2Go,
  ClassicBookmark2Set,
  ClassicBookmark3Go,
  ClassicBookmark3Set,
  ClassicClearSelection,
  ClassicGroup0Recall,
  ClassicGroup0Set,
  ClassicGroup0Add,
  ClassicGroup1Recall,
  ClassicGroup1Set,
  ClassicGroup1Add,
  ClassicGroup2Recall,
  ClassicGroup2Set,
  ClassicGroup2Add,
  ClassicGroup3Recall,
  ClassicGroup3Set,
  ClassicGroup3Add,
  ClassicGroup4Recall,
  ClassicGroup4Set,
  ClassicGroup4Add,
  ClassicGroup5Recall,
  ClassicGroup5Set,
  ClassicGroup5Add,
  ClassicGroup6Recall,
  ClassicGroup6Set,
  ClassicGroup6Add,
  ClassicGroup7Recall,
  ClassicGroup7Set,
  ClassicGroup7Add,
  ClassicGroup8Recall,
  ClassicGroup8Set,
  ClassicGroup8Add,
  ClassicGroup9Recall,
  ClassicGroup9Set,
  ClassicGroup9Add,
  ClassicActionMenu,
  ClassicBuildMenu,
  ClassicProductionMenu,
  ClassicCmdAttack,
  ClassicCmdAttackQueue,
  ClassicCmdMove,
  ClassicCmdMoveQueue,
  ClassicCmdStop,
  ClassicCmdStopQueue,
  ClassicCmdPatrol,
  ClassicCmdPatrolQueue,
  ClassicCmdSmart,
  ClassicCmdSmartQueue,
  ClassicCmdHold,
  ClassicCmdHoldQueue,
  ClassicHelp,
  ClassicRepeat,
  ClassicPrevious,
  ClassicResources,
  ClassicProduction,
  ClassicEnemies,
  ClassicLocation,
  ClassicDescribe,
  ClassicSelection,
  ClassicPause,
  ClassicFaster,
  ClassicSlower,
  ClassicVolumeUp,
  ClassicVolumeDown,
  ClassicSpeech,
  ClassicLanguage,
  ClassicMissingTranslations,
  ClassicSounds,
  ClassicCoords,

  // ---- [classic.navigate] Navigate submode (18 actions) ----
  ClassicNavNorth,
  ClassicNavSouth,
  ClassicNavWest,
  ClassicNavEast,
  ClassicNavFastNorth,
  ClassicNavFastSouth,
  ClassicNavFastWest,
  ClassicNavFastEast,
  ClassicNavJumpNorth,
  ClassicNavJumpSouth,
  ClassicNavJumpWest,
  ClassicNavJumpEast,
  ClassicNavSelectUnit,
  ClassicNavSelectSameType,
  ClassicNavCycleUnitNext,
  ClassicNavCycleUnitPrev,
  ClassicNavFilterPrev,
  ClassicNavFilterNext,

  // ---- [classic.select] Category-select submode (6 actions) ----
  ClassicSelectPrevCategory,
  ClassicSelectNextCategory,
  ClassicSelectPrevUnit,
  ClassicSelectNextUnit,
  ClassicSelectToggleUnit,
  ClassicSelectAddCategory,
};

// Complete declarative metadata describing one registered action.
struct ActionInfo {
  ActionId id;
  const char* configKey;    // Key name in keymaps/*.keys and keys/<lang>.ini
  const char* context;      // INI section name ("rts", "quick.triggers", "classic", ...)
  ActionUiGroup group;      // Page/group in the F10 -> Key bindings menu
  const char* labelLangKey; // Translation key for the human-readable menu label
  const char* labelArg;     // Optional single format argument ("" when unused)
  bool labelArgIsLangKey;   // True if labelArg must itself be translated (e.g. "DIR_N", "SLOT_0")
  bool allowedInReplay;     // True if safe/useful in replays and observer slots
  bool breaksFollow;        // True if triggering this action stops Sound RTS unit-follow (Space)
  bool showInMenu;          // True if listed in the F10 -> Key bindings menu
};

// Returns the immutable master list of all registered actions in canonical
// UI declaration order.
const std::vector<ActionInfo>& allActions();

// Looks up an action by its enum identifier, or nullptr for ActionId::None or
// an unknown value.
const ActionInfo* actionById(ActionId id);

// Looks up an action by (context, configKey), matching case-insensitively so
// normalized lowercase KeyMap identifiers always resolve. Returns nullptr if
// no matching action exists.
const ActionInfo* actionByConfigKey(const std::string& context, const std::string& configKey);

// Returns pointers to every registered action belonging to `context` (matched
// case-insensitively), preserving the canonical order from allActions().
std::vector<const ActionInfo*> actionsInContext(const std::string& context);

}  // namespace bc
