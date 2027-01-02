// BlindCraft - everything that happens during one match.
// SPDX-License-Identifier: MIT
#pragma once

#include <BWAPI.h>

#include <array>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../core/ActionRegistry.h"
#include "../core/EventBatcher.h"
#include "../core/KeyMap.h"
#include "../core/Triggers.h"
#include "Context.h"
#include "Describe.h"
#include "Menu.h"
#include "UnitVoices.h"

namespace bc {

class Session {
 public:
  explicit Session(Context& ctx);
  ~Session() {
    setCapturing(false);
    silenceMovement();
  }
  Session(const Session&) = delete;
  Session& operator=(const Session&) = delete;

  void onStart();
  void onFrame();
  // F10: BlindCraft's spoken replacement for StarCraft's game menu.
  void openGameMenu();
  // Set when the player chose "Exit StarCraft"; main() closes it.
  bool exitRequested() const { return exitRequested_; }
  void setRtsControls(bool on);
  void onEnd(bool isWinner);
  // How the match ended, as a translation key; empty while it goes on.
  const std::string& result() const { return result_; }
  void onEvent(const BWAPI::Event& e);
  void onKey(const KeyEvent& k);

 private:
  enum class Mode { Navigate, Select };
  enum class Filter { Map, OwnBuildings, OwnUnits, Enemies, Resources, IdleWorkers, Count };

  // ---- keys (Session.cpp)
  // Resolves a runtime KeyEvent through an ordered list of KeyMap contexts
  // into its registered ActionInfo metadata, or nullptr if unbound.
  const ActionInfo* resolveAction(const KeyEvent& k, std::initializer_list<const char*> contexts) const;
  // Shared handler for actions common to Sound RTS and Classic (volume, speed,
  // pause, speech, language, sounds, speech history, missing translations).
  bool executeCommonAction(ActionId id, bool repeat);
  // Resolves and dispatches a key event while Classic (BlindCraft) controls
  // are active, cascading through the active submode context
  // ([classic.select] or [classic.navigate]) before [classic].
  bool classicKey(const KeyEvent& k);
  // Dispatches Classic-specific actions not handled by executeCommonAction().
  bool executeClassicAction(ActionId id);
  void help();
  void setMode(Mode m);

  // ---- what the mission waits for (Mission.cpp)
  void loadMission();
  int missionPlayer() const;
  bool missionHeard(const std::string& line, std::string& say);
  std::string missionUnits(uint16_t unit, uint32_t n) const;
  std::string missionCompare(uint8_t comparison, const std::string& what) const;
  int missionCount(BWAPI::Player p, uint16_t unit, const MapLocation* in) const;
  std::string missionCondition(const TrigCondition& c, BWAPI::TilePosition& go) const;
  std::string missionWaiting(BWAPI::TilePosition* go);
  std::string missionSteps(BWAPI::TilePosition* go);
  void speakMissionWaiting();
  std::string missionReport();
  MissionScript mission_;
  std::string missionSource_;
  std::string missionTried_;  // which archives were looked in, for reports
  std::vector<std::string> missionKeys_;  // each trigger's texts, as match keys
  std::vector<bool> missionSeen_;         // triggers whose text StarCraft showed
  int missionLast_ = -1;
  std::string joinedKey_;                 // the whole message just said
  uint64_t joinUntilMs_ = 0;
  std::vector<std::pair<std::string, uint64_t>> recentLines_;

  // ---- cursor & navigation (Navigation.cpp)
  void moveCursor(int dx, int dy, int step);
  void setCursor(BWAPI::TilePosition p, bool speak, bool sound);
  void describeCursor(bool full);
  void speakTile(bool terrainChanged);
  void jumpInDirection(int dx, int dy);
  void cycleFilterList(int dir);
  void cycleFilter();
  bool matchesFilter(BWAPI::Unit u, Filter f) const;
  std::vector<BWAPI::Unit> filterUnits(Filter f) const;
  void cycleUnitAtCursor(int dir);
  BWAPI::Unit unitAtCursor() const;  // the focused one of the stack
  void followCamera();
  float panOf(BWAPI::TilePosition p) const;  // map-wide pan
  float panRelative(BWAPI::TilePosition p) const;  // relative to cursor

  // ---- selection (Selection.cpp)
  void toggleSelect(BWAPI::Unit u);
  void selectSameTypeNearCursor();
  void clearSelection();
  void pruneSelection();
  std::vector<BWAPI::Unit> commandUnits() const;  // selection, or unit at cursor
  void speakSelection();
  void setGroup(int g);
  void recallGroup(int g);
  void addToGroup(int g);
  void buildCategories();
  void speakCategoryUnit();

  // ---- commands & menus (Commands.cpp)
  void command(char which, bool queue);
  void openActionMenu();
  // Zerg: morph up to `count` larvae at once (as many as you can afford),
  // from the commanded Hatcheries first, like selecting several larvae.
  void trainFromLarvae(BWAPI::UnitType type, int count);
  std::vector<BWAPI::Unit> freeLarvae() const;
  // Why `t` can't be made right now ("needs a Machine Shop on this Factory,
  // not enough gas"), or "" if it can. `producer` may be null.
  std::string whyUnavailable(BWAPI::UnitType t, BWAPI::Unit producer) const;
  // Transports: a transport or Bunker of yours with room for `u`, nearest first.
  BWAPI::Unit transportFor(BWAPI::Unit u) const;
  Menu actionMenu(const std::vector<BWAPI::Unit>& units);
  void openBuildMenu();
  MenuPage buildPage();
  void openProductionMenu();
  void openMenu(Menu m) { menus_.push(std::move(m)); }
  BWAPI::Unit pickWorker(BWAPI::UnitType building) const;
  void placeBuilding(BWAPI::Unit worker, BWAPI::UnitType type);
  void train(BWAPI::UnitType type);
  void research(BWAPI::TechType tech);
  void upgrade(BWAPI::UpgradeType up);
  void useTech(BWAPI::TechType tech);
  void reportResult(bool ok, const std::string& okText);
  // A sentence for the journal: BWAPI's last error, in its own words.
  static std::string bwapiError();

  // ---- information keys (Info.cpp)
  void speakResources();
  void speakProduction();
  void speakEnemies();
  void speakLocation();
  void togglePause();
  void changeSpeed(int dir);
  void cycleLanguage();
  void writeMissingTranslations();

  // ---- keys (KeyBindings.cpp): one KeyMap for all bindable controls ([rts],
  // [classic*], and [quick.*]), from built-in defaults, keymaps/en.keys,
  // keymaps/<language>.keys and the player's own keys/<language>.ini, which
  // the Key bindings menu edits. Each language has its own keys. Action
  // metadata and menu organization come directly from ActionRegistry.
  void reloadKeys();       // at start and when the language changes
  bool saveKeys(KeyMap staged, const KeyMap::ActionKeys& personal);
  void warnUnreadableKeys();
  void syncHookAltKeys();  // sync KeyboardHook's captured Alt keys for the active layout
  void migrateOldKeys();   // rts_keys in blindcraft.ini (before alpha.46) into this language's file
  std::string userKeysPath() const;
  std::string keyLabel(const std::string& context, const std::string& id) const;
  void openKeyBindings(size_t page = 0, size_t item = 0, bool quiet = false);
  // Submenu for an action that already has shortcuts: change a shortcut, add
  // an additional shortcut, or clear all shortcuts for that action.
  void openActionKeyMenu(const std::string& ctx, const std::string& id, const std::string& label,
                         size_t page, size_t item);
  // Starts or stops key-binding capture and mirrors the state to KeyboardHook.
  void setCapturing(bool on, bool adding = false);
  bool captureKey(const KeyEvent& k);  // true while waiting for a new key
  KeyMap keys_;      // what's in effect
  KeyMap keysBase_;  // the same without the player's own file
  KeyMap::FileSnapshot keysFile_;
  KeyMap::ActionKeys personalKeys_;
  bool capturing_ = false;
  bool captureAdding_ = false;
  std::string captureCtx_, captureId_, captureLabel_;
  std::optional<KeyCombo> captureCombo_;
  size_t capturePage_ = 0, captureItem_ = 0;

  // Where a unit really is: a loaded unit is where its transport is.
  static BWAPI::TilePosition placeOf(BWAPI::Unit u);

  // ---- fog of war memory (Tracking.cpp), as StarCraft shows it: resources
  // on explored ground, and enemy buildings where you last saw them.
  struct Remembered {
    BWAPI::UnitType type;
    BWAPI::TilePosition tile;
    int resources = 0;
    bool enemy = false;
  };
  std::map<int, Remembered> remembered_;  // unit id -> last sight
  void updateFogMemory();
  // Things remembered on the square that can't be seen right now.
  std::vector<Remembered> rememberedOnSquare(int sx, int sy) const;

  // ---- following and markers (RtsControls.cpp)
  bool follow_ = false;  // Space: the view follows who you command, like SoundRTS
  uint64_t lastFollowMs_ = 0;
  void followGroup();
  std::array<BWAPI::TilePosition, 4> markers_{{BWAPI::TilePositions::Invalid, BWAPI::TilePositions::Invalid,
                                               BWAPI::TilePositions::Invalid, BWAPI::TilePositions::Invalid}};

  // ---- unit numbers and build orders (Tracking.cpp)
  // Each of your units keeps a number for its type, like SoundRTS's
  // "zealot1": the lowest free one when it appears, so a new Zealot takes
  // the number of one that died.
  static int numberFamily(BWAPI::UnitType t);
  void assignNumbers();
  int unitNumber(BWAPI::Unit u);
  std::string unitName(BWAPI::Unit u);
  std::map<int, int> unitNum_, unitFamily_;   // unit id -> number, number family
  std::map<int, std::set<int>> usedNums_;     // family -> numbers in use
  // Build orders followed until the building starts or the worker gives up.
  struct BuildJob {
    int worker = 0;
    BWAPI::UnitType type;
    BWAPI::TilePosition spot;
    uint64_t sinceMs = 0;
    std::string who;  // "Probe 12", as it was when ordered
  };
  std::vector<BuildJob> buildJobs_;
  void trackBuild(BWAPI::Unit worker, BWAPI::UnitType type, BWAPI::TilePosition spot);
  bool buildStarted(BWAPI::Unit building);  // true if it answered a tracked order
  void checkBuildJobs();
  bool hasBuildJob(int workerId) const;
  void workerReport();
  std::map<int, int> gasHome_;  // worker id -> the refinery it works
  std::map<int, int> carried_;  // transport id -> how many it held last second
  // Groups sent somewhere get a spot each, spread over the square, so big
  // units don't crowd one point; the order is then followed until they stop.
  std::vector<BWAPI::Position> spreadSpots(const std::vector<BWAPI::Unit>& units, BWAPI::TilePosition centre,
                                           int radius) const;
  struct MoveJob {
    std::vector<std::pair<int, BWAPI::Position>> units;  // unit id, its spot
    std::string where;
    uint64_t sinceMs = 0;
  };
  std::vector<MoveJob> moveJobs_;
  void trackMove(const std::vector<BWAPI::Unit>& units, const std::vector<BWAPI::Position>& spots,
                 const std::string& where);
  void checkMoveJobs();
  void helperMerge();
  void checkTransports();

  // ---- landing and add-ons (Landing.cpp)
  // Room to the right of a building at `p` for its add-on (true for types
  // that take none).
  bool addonRoom(BWAPI::TilePosition p, BWAPI::UnitType type) const;
  // The best place for lifted `b` to land: on your square (Sound RTS) or
  // near the cursor; back where it took off from, or onto its own add-on,
  // else with room for an add-on, nearest the middle. Invalid (and why) if
  // nowhere fits.
  BWAPI::TilePosition landingSpot(BWAPI::Unit b, const std::set<BWAPI::TilePosition>& taken, std::string* why,
                                  bool* withAddonRoom);
  std::string addonBlocker(BWAPI::Unit b) const;  // what's in the add-on's way, in words
  // No room for the add-on where `b` stands: it lifts, lands nearby where
  // there is, then builds it.
  void addonElsewhere(BWAPI::Unit b, BWAPI::UnitType addon);
  struct AddonJob {
    int building = 0;
    BWAPI::UnitType addon;
    BWAPI::TilePosition landAt;
    int stage = 0;  // 0 lift, 1 land, 2 build
    uint64_t sinceMs = 0, triedMs = 0;
  };
  std::vector<AddonJob> addonJobs_;
  void checkAddonJobs();
  std::map<int, BWAPI::TilePosition> liftedFrom_;  // building id -> where it took off

  // ---- getting units out of transports (Transports.cpp)
  // Where a passenger can stand if let out near `around`: walkable ground with
  // no building on it, nearest first within 10 tiles; Invalid if none.
  BWAPI::Position dropSpot(BWAPI::Position around) const;
  enum class Then { Nothing, Build, Move, Attack };
  struct DropJob {
    int unit = 0, transport = 0;
    BWAPI::Position drop;
    Then then = Then::Nothing;
    BWAPI::UnitType build;
    BWAPI::TilePosition buildAt;
    BWAPI::Position goTo;
    uint64_t sinceMs = 0, arrivedMs = 0, triedMs = 0;
    int tries = 0, moves = 0;
    std::string who, from;  // "Probe 3", "Shuttle 1", as they were when ordered
  };
  std::vector<DropJob> dropJobs_;
  // Lets loaded `u` out near `around` (a flying transport carries it there
  // first), then builds, moves or attack-moves if asked, and says how it
  // went. False (and says why) if it can't start.
  bool dropOff(BWAPI::Unit u, BWAPI::Position around, Then then,
               BWAPI::UnitType build = BWAPI::UnitTypes::None,
               BWAPI::TilePosition buildAt = BWAPI::TilePositions::Invalid,
               BWAPI::Position goTo = BWAPI::Positions::Invalid, bool sendTransport = true);
  void cancelDropJobs(const std::vector<BWAPI::Unit>& units);
  void checkDropJobs();  // a few times a second

  // ---- footsteps and engine sounds (Movement.cpp)
  void movementSounds();   // every other frame
  void silenceMovement();  // fades out the hums (game over, sounds off)
  void openMovementSounds(size_t at = 0, bool reopen = false);  // reopen: quietly, after a change
  int nextStepFrame_[2][5] = {};  // [who you command, enemies][gait]: when the next step falls

  // ---- bug reports (Diagnostics.cpp)
  // Units you commanded lately, their transports and passengers: what they
  // do is noted in the journal whenever it changes.
  void watch(BWAPI::Unit u) const;
  void watchUnits();
  std::string unitLabel(BWAPI::Unit u);   // "Probe 3 #57"
  std::string unitState(BWAPI::Unit u);   // order, place, transport... in BWAPI's words
  std::string tileReport(BWAPI::TilePosition t) const;
  void writeReport();  // Ctrl+Shift+F2
  mutable std::map<int, uint64_t> watched_;  // unit id -> watch until (ms)
  std::map<int, std::string> watchState_;    // unit id -> its last noted state
  int lastWatchFrame_ = -1;
  // Where the game's sound comes from: the camera, the game window, the
  // fighting around you. Noted in the journal when it changes.
  void watchSound();
  void frameWork();
  void keepCamera();
  void* gameWindow_ = nullptr;  // StarCraft's window (an HWND)
  bool mouseParkedNoted_ = false;
  uint64_t speedSinceMs_ = 0;
  int framesThisSecond_ = 0, lastFps_ = -1;
  double slowestFrameMs_ = 0, lastSlowestMs_ = 0;
  std::string focusReport(bool detail);
  BWAPI::Position cameraSet_{-1, -1};      // where followCamera last put the screen
  BWAPI::Position cameraNoted_{-1, -1};    // last unexpected screen position noted
  int foregroundNoted_ = -1;               // 1 StarCraft active, 0 not, -1 unknown
  std::string fightNoted_;
  uint64_t fightNotedMs_ = 0;

  // ---- StarCraft's own sounds for BlindCraft's cues (GameSounds.cpp)
  void loadCueSounds();
  void openSoundPicker(size_t at = 0);
  void openSoundFolders(int cue, size_t page = 0, size_t item = 0);
  std::string cueSetting(int cue) const;  // "" default, "tone", or a path
  // StarCraft's "building placed" sound for the building's race, when a
  // build order is accepted (before the worker gets there).
  void playPlacedSound(BWAPI::UnitType building, BWAPI::TilePosition spot);
  std::map<int, std::shared_ptr<const std::vector<float>>> placedByRace_;
  bool placedSearched_ = false;

  // ---- optional helpers (Helpers.cpp), all off unless switched on
  bool helperOn(const char* name) const;
  void runHelpers();
  void helperWorkers();
  void helperProduce();
  void helperSupply();
  void helperBattles();
  void helperDefend();
  std::map<int, uint64_t> defendOrderedMs_;  // unit id -> when Defend last sent it
  std::map<int, BWAPI::TilePosition> defendHome_;  // where Defend found it; it stays near
  std::map<int, std::pair<int, uint64_t>> gasSent_;  // worker id -> (refinery id, when sent)
  // A Battle-summary area containing this tile counts the death; true if
  // it did (then the usual lost/killed announcement is skipped).
  bool battleDeath(BWAPI::Unit u);
  void rallyNewUnit(BWAPI::Unit u);
  void setRally(BWAPI::TilePosition p);
  void toggleKeepTraining(BWAPI::UnitType producer, BWAPI::UnitType t, const std::vector<BWAPI::Unit>& units);
  BWAPI::TilePosition autoSpot(BWAPI::UnitType type, BWAPI::TilePosition around, BWAPI::Unit worker) const;
  void noteManual(const std::vector<BWAPI::Unit>& units, bool manual);
  void openHelpersMenu(size_t at = 0);
  // Practice (single player): StarCraft's own cheat codes, sent as chat.
  void openPracticeMenu(size_t at = 0);
  std::set<std::string> cheatsOn_;  // toggles StarCraft flips each time the code is sent
  std::string battleList(const std::vector<BWAPI::Unit>& units) const;
  std::set<int> manual_;                    // workers the player sent somewhere themselves
  std::map<int, BWAPI::UnitType> keepTraining_;  // building id -> what it keeps making
  void helperSupplyFor(BWAPI::Race race);
  std::map<int, bool> supplyWarned_;           // per race
  std::map<int, uint64_t> lastSupplyBuildMs_;  // per race
  BWAPI::TilePosition rally_ = BWAPI::TilePositions::Invalid;
  struct Battle {
    int sx = 0, sy = 0;
    uint64_t startMs = 0, reportMs = 0, activeMs = 0;
    int lost = 0, killed = 0;
  };
  std::vector<Battle> battles_;

  // ---- about this map (MapInfo.cpp)
  void openMapInfo();
  std::vector<std::string> mapInfoLines();
  std::vector<std::string> mapInfo_;  // worked out once per match
  std::vector<BWAPI::TilePosition> mapInfoGo_;  // per line: where Enter takes you (Invalid: nowhere)

  // ---- where you can build (BuildLayer.cpp)
  enum class BuildHere { Yes, NeedsPower, NeedsCreep, OnCreep, Blocked, Unexplored };
  BuildHere buildHere(BWAPI::TilePosition p) const;
  // Whose rules the building layer follows: the chosen building's race, else
  // the commanded worker's (a Mind Controlled Drone builds on creep), else yours.
  BWAPI::Race buildRace() const;
  // A word for the tile when its build status differs from the last tile's.
  std::string buildWord(BWAPI::TilePosition p);
  void buildChime(BWAPI::TilePosition p);
  int readyTilesInSquare(int sx, int sy) const;
  BWAPI::UnitType chosenBuilding() const;
  // Where `type` fits on the square (Invalid if nowhere) and, if nowhere, why.
  // `builder` (optional) is the worker, which doesn't block its own spot.
  BWAPI::TilePosition fitOnSquare(BWAPI::UnitType type, int sx, int sy, std::string* why,
                                  BWAPI::Unit builder = nullptr) const;
  std::string squareBuildNote(int sx, int sy) const;
  void findBuildSquare(int dir);
  void speakBuildStatus();
  BuildHere lastBuildHere_ = BuildHere::Unexplored;

  // ---- Sound RTS controls (RtsControls.cpp), the default scheme
  bool rtsKey(const KeyEvent& k);
  bool executeRtsAction(ActionId id);
  void rtsHelp();
  int squareSize() const;
  int squaresX() const;
  int squaresY() const;
  BWAPI::TilePosition squareCentre(int sx, int sy) const;
  std::string squareName(int sx, int sy) const;
  std::vector<BWAPI::Unit> squareUnits(int sx, int sy) const;
  void setSquare(int sx, int sy, bool speak);
  void moveSquare(int dx, int dy, int step);
  void describeSquare(bool full);
  void cycleSquares(int dir, int kind);
  void toggleZoom();
  void cycleTarget(int dir, bool usefulOnly);
  void clearTarget();
  void examine();
  using UnitPred = std::function<bool(BWAPI::Unit)>;
  void controlOne(int dir, const std::string& key, const UnitPred& pred, bool local, const std::string& what);
  void controlAll(const UnitPred& pred, bool local, const std::string& what);
  bool isSoldier(BWAPI::Unit u) const;
  static int soldierSlot(BWAPI::UnitType t);
  // Ctrl+Shift+R..P / Shift+F..;: one unit type of a kind at a time.
  void cycleTypeInSlot(int slot, bool local, const std::string& key);
  std::string typeCycleKey_;
  size_t typeCycleIndex_ = 0;
  std::vector<MenuItem> currentOrders();
  void setOrderFocus(const MenuItem& item);
  void announceSelectedOrder(const MenuItem& item);
  void cycleOrder(int dir);
  void runOrder(bool queue, bool previous);
  void sayGameTime();
  void sayHealth();

  // ---- quick-command shortcut layers (QuickCommands.cpp)
  void enterQuickLayer(QuickLayer layer);
  void setQuickLayer(QuickLayer layer);
  bool handleQuickKey(const KeyEvent& k);
  void speakQuickLayerHelp(QuickLayer layer);
  QuickLayer quickLayer_ = QuickLayer::None;

  // ---- events & alerts (Events.cpp)
  void tick();  // about once a second
  void flushBatches();
  void checkUnderAttack();
  void checkSupply();
  void checkIdleWorkers();
  void checkResearch();
  void unitReady(BWAPI::Unit u);
  bool ignoredType(BWAPI::UnitType t) const;
  // Text StarCraft writes over the map: mission hints, new objectives.
  void readScreenText();
  std::vector<std::string> screenText_;
  uint64_t lastScreenTextMs_ = 0;
  struct Chat {
    std::string name, text;
    uint64_t atMs = 0;
  };
  std::vector<Chat> recentChat_;  // already spoken, and about to show up there

  Context& ctx_;
  Describer d_;
  Mode mode_ = Mode::Navigate;
  Filter filter_ = Filter::Map;
  MenuStack menus_;

  BWAPI::TilePosition cursor_{0, 0};
  int mapW_ = 0, mapH_ = 0;
  size_t stackIndex_ = 0;      // which unit of a stack N has focused
  int filterListIndex_ = -1;   // PageUp/PageDown position

  std::vector<BWAPI::Unit> selection_;
  std::array<std::vector<BWAPI::Unit>, 10> groups_;
  std::array<BWAPI::TilePosition, 3> bookmarks_{};
  std::array<bool, 3> bookmarkSet_{};
  BWAPI::TilePosition lastAlert_ = BWAPI::TilePositions::Invalid;
  int lastGroupKey_ = -1;
  uint64_t lastGroupMs_ = 0;

  struct Category {
    std::string label;
    std::vector<BWAPI::Unit> units;
  };
  std::vector<Category> categories_;
  size_t catIndex_ = 0, unitIndex_ = 0;

  EventBatcher batcher_{1200};
  Cooldown attackCooldown_{15000};
  Cooldown chatterCooldown_{20000};
  std::set<int> seenEnemies_;
  std::set<std::pair<int, int>> announcedReady_;  // (unit id, type id)
  std::set<int> researched_;
  std::map<int, int> upgradeLevels_;
  int lastIdleWorkers_ = 0;
  bool supplyBlocked_ = false;
  uint64_t lastTickMs_ = 0;
  int speedIndex_ = 0;

  void confirm(const std::string& question, std::function<void()> yes);
  bool exitRequested_ = false;
  std::string result_;
  // Unit voices: "what?" when chosen, "yes, sir" when ordered.
  void voiceWhat(BWAPI::Unit u);
  void voiceYes();
  UnitVoices voices_{ctx_};
  BWAPI::Unit lastVoiced_ = nullptr;
  int voicedTimes_ = 0;
  uint64_t lastVoicedMs_ = 0;

  // Sound RTS controls
  bool rts_ = true;
  bool zoom_ = false;
  int squareX_ = 0, squareY_ = 0;
  BWAPI::Unit target_ = nullptr;
  std::string controlKey_;  // which Q/W/E/R... key the cycle below belongs to
  size_t controlIndex_ = 0;
  std::string orderKey_;      // the order A last chose (its label before the first comma)
  size_t orderIndex_ = 0;     // and where it was in the list
  std::string lastRunOrder_;  // for Alt+R / Alt+G
  bool queueNext_ = false;    // Shift+Enter: queue the order
  int squareCycle_ = -1;      // Page Up/Down position
};

} // namespace bc
