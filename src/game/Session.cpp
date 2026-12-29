// SPDX-License-Identifier: MIT
//
// Key handling. The full key list is in docs/KEYS.md; keep the two in step.
#include <chrono>

#include "Session.h"

#include <cctype>

#include <algorithm>

#include "../core/Direction.h"
#include "../core/KeyCombo.h"
#include "../platform/Win.h"

using namespace BWAPI;

namespace bc {

Session::Session(Context& ctx) : ctx_(ctx), d_(ctx), menus_(ctx) {
  d_.numberOf = [this](Unit u) { return unitNumber(u); };
  // Determine the active control scheme before reloadKeys() so syncHookAltKeys()
  // registers the right Alt shortcuts for the initial layout.
  rts_ = ctx_.config.getString("controls", "soundrts") != "classic";
  ctx_.keys.setRtsControls(rts_);
  reloadKeys();
  loadCueSounds();
}

void Session::setRtsControls(bool on) {
  setCapturing(false);
  rts_ = on;
  zoom_ = false;
  target_ = nullptr;
  setQuickLayer(QuickLayer::None);
  ctx_.keys.setRtsControls(on);
  syncHookAltKeys();
  ctx_.config.set("controls", on ? "soundrts" : "classic");
  ctx_.saveConfig();
  ctx_.audio.modeChange();
  ctx_.say(on ? "CONTROLS_RTS" : "CONTROLS_CLASSIC");
  if (on) setSquare(cursor_.x / squareSize(), cursor_.y / squareSize(), false);
}

void Session::onStart() {
  assignNumbers();
  // Journal lines get the game time: "12:34".
  ctx_.clock = [] {
    if (!Broodwar->isInGame()) return std::string();
    const int s = Broodwar->getFrameCount() / 24;
    return std::to_string(s / 60) + (s % 60 < 10 ? ":0" : ":") + std::to_string(s % 60);
  };
  ctx_.note("game", "started on " + Broodwar->mapFileName());
  // Without this flag BWAPI blocks the player's own mouse and keyboard.
  Broodwar->enableFlag(Flag::UserInput);
  mapW_ = Broodwar->mapWidth();
  mapH_ = Broodwar->mapHeight();
  loadMission();
  Player me = Broodwar->self();

  std::string line = ctx_.t("GAME_START", {Broodwar->mapName()});
  if (me && !Broodwar->isReplay()) {
    std::string vs;
    for (Player p : Broodwar->enemies()) {
      if (!vs.empty()) vs += ", ";
      vs += d_.name(p->getRace());
    }
    line += " " + ctx_.t("MATCHUP", {d_.name(me->getRace()), vs.empty() ? "?" : vs});
    // Did StarCraft give you the race you chose? (A reported problem; the
    // log line says which game type and races were involved.)
    const std::string chosen = ctx_.config.getString("setup_race", "Random");
    const std::string mode = ctx_.config.getString("setup_mode", "");
    auto lower = [](std::string x) {
      for (char& ch : x) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
      return x;
    };
    if (mode != "manual" && lower(chosen).rfind("random", 0) != 0 && lower(chosen) != lower(me->getRace().getName())) {
      line += " " + ctx_.t("RACE_MISMATCH", {d_.name(me->getRace()), chosen});
      if (ctx_.log)
        ctx_.log("Race mismatch: chose " + chosen + ", got " + me->getRace().getName() + "; enemy race chosen " +
                 ctx_.config.getString("setup_enemy_race", "?") + ", game type " +
                 ctx_.config.getString("setup_game_type", "?") + ", map " + Broodwar->mapFileName() +
                 ", enemies " + vs);
    }
    const TilePosition home = me->getStartLocation();
    if (home.isValid()) {
      const Compass area = mapArea(home.x, home.y, mapW_, mapH_);
      line += " " + (area == Compass::Here ? ctx_.t("BASE_AREA_CENTRE")
                                           : ctx_.t("BASE_AREA", {ctx_.t(compassKey(area))}));
      cursor_ = TilePosition(home.x + 2, home.y + 1);
    }
    for (UpgradeType u : UpgradeTypes::allUpgradeTypes())
      upgradeLevels_[u.getID()] = me->getUpgradeLevel(u);
    for (TechType t : TechTypes::allTechTypes())
      if (me->hasResearched(t)) researched_.insert(t.getID());
  }
  if (rts_) {
    setSquare(cursor_.x / squareSize(), cursor_.y / squareSize(), false);
    line += " " + ctx_.t("START_SQUARE", {squareName(squareX_, squareY_)});
    ctx_.say("PRESS_F1_FOR_HELP_AFTER", {line});
  } else {
    ctx_.say("PRESS_H_FOR_HELP_AFTER", {line});
  }
  followCamera();
}

void Session::onEnd(bool isWinner) {
  setCapturing(false);
  silenceMovement();
  setQuickLayer(QuickLayer::None);
  flushBatches();
  result_ = isWinner ? "VICTORY" : "DEFEAT";
}

// How fast the game goes, and how long BlindCraft takes over each frame:
// StarCraft waits for BlindCraft every frame, so a slow one stalls the game.
void Session::onFrame() {
  const auto t0 = std::chrono::steady_clock::now();
  frameWork();
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  slowestFrameMs_ = std::max(slowestFrameMs_, ms);
  ++framesThisSecond_;
  if (ctx_.nowMs - speedSinceMs_ >= 1000) {
    if (speedSinceMs_ != 0) {
      lastFps_ = framesThisSecond_;
      lastSlowestMs_ = slowestFrameMs_;
      // Fastest speed is about 24 frames a second; well under that, or a
      // long frame of BlindCraft's, is worth a line in the journal.
      if (!Broodwar->isPaused() && (framesThisSecond_ < 8 || slowestFrameMs_ > 80))
        ctx_.note("speed", std::to_string(framesThisSecond_) + " game frames in the last second; BlindCraft's slowest took " +
                               std::to_string(static_cast<int>(slowestFrameMs_)) + " ms");
    }
    speedSinceMs_ = ctx_.nowMs;
    framesThisSecond_ = 0;
    slowestFrameMs_ = 0;
  }
}

void Session::frameWork() {
  if (rts_) followGroup();
  keepCamera();
  watchUnits();
  if (Broodwar->getFrameCount() % 24 == 11) watchSound();
  if (Broodwar->getFrameCount() % 2 == 0) movementSounds();
  if (!dropJobs_.empty() && Broodwar->getFrameCount() % 6 == 0) checkDropJobs();
  if (!addonJobs_.empty() && Broodwar->getFrameCount() % 6 == 3) checkAddonJobs();
  if (ctx_.nowMs - lastTickMs_ >= 1000) {
    lastTickMs_ = ctx_.nowMs;
    tick();
  }
  flushBatches();
  readScreenText();
}

void Session::setMode(Mode m) {
  const bool changed = mode_ != m;
  mode_ = m;
  if (changed) syncHookAltKeys();
  ctx_.audio.modeChange();
  if (m == Mode::Navigate) {
    ctx_.say("MODE_NAVIGATION");
  } else {
    buildCategories();
    ctx_.say("MODE_SELECTION");
    speakCategoryUnit();
  }
}

void Session::onKey(const KeyEvent& k) {
  switch (k.kind) {
    case KeyEvent::Kind::PassthroughOn:
      setCapturing(false);
      setQuickLayer(QuickLayer::None);
      ctx_.say("KEYS_TO_STARCRAFT");
      return;
    case KeyEvent::Kind::PassthroughOff: ctx_.say("KEYS_TO_BLINDCRAFT"); return;
    case KeyEvent::Kind::ChatPending:
      // Clear any armed quick layer or BlindCraft menu immediately so an
      // aborted F7 open never leaves modal state silently active underneath.
      setQuickLayer(QuickLayer::None);
      menus_.clear();
      return;
    case KeyEvent::Kind::ChatStarted:
      setCapturing(false);
      setQuickLayer(QuickLayer::None);
      menus_.clear();
      ctx_.say("CHAT_OPEN");
      return;
    case KeyEvent::Kind::ChatEnded: ctx_.say("CHAT_CLOSED"); return;
    case KeyEvent::Kind::Key: break;
  }
  if (!k.repeat) {
    const std::string name = KeyCombo{k.vk, k.ctrl, k.shift, k.alt}.name();
    ctx_.note("key", name.empty() ? "key " + std::to_string(k.vk) : name);
  }
  // Run key-binding capture BEFORE Ctrl+Shift+F2 and F10 so F11, F10, and
  // Ctrl+Shift+F2 all announce KB_RESERVED without toggling passthrough,
  // writing a bug report, or opening the game menu while capturing.
  if (captureKey(k)) return;
  // Ctrl+Shift+F2: a bug report of the last few minutes, from anywhere.
  if (k.vk == vkey::F2 && k.ctrl && k.shift && !k.alt) {
    if (!k.repeat) writeReport();
    return;
  }
  // F10 is StarCraft's game menu key; StarCraft's own menu doesn't read, so
  // BlindCraft's spoken one opens instead, over anything else.
  if (k.vk == vkey::F10 && !k.alt) {
    if (!k.repeat) {
      setQuickLayer(QuickLayer::None);
      menus_.clear();
      openGameMenu();
    }
    return;
  }
  if (k.vk == vkey::F1 && k.ctrl && k.shift && !k.alt) {
    if (!k.repeat) setRtsControls(!rts_);
    return;
  }
  if (menus_.isOpen()) {
    menus_.key(k);
    return;
  }
  if (rts_) {
    if (quickLayer_ != QuickLayer::None) {
      // Let the active pause shortcut cancel an open quick layer and pause
      // immediately rather than failing with QUICK_NO_MATCH.
      if (const ActionInfo* info = resolveAction(k, {kContextRts})) {
        if (info->id == ActionId::RtsSettingsPause) {
          executeCommonAction(info->id, k.repeat);
          return;
        }
      }
    }
    if (handleQuickKey(k)) return;
    rtsKey(k);
    return;
  }
  classicKey(k);
}

// Resolves a runtime KeyEvent against an ordered cascade of KeyMap contexts
// (e.g. [quick.triggers] before [rts]) and returns the declarative ActionInfo
// of the first matching registered action, or nullptr if nothing is bound.
const ActionInfo* Session::resolveAction(const KeyEvent& k, std::initializer_list<const char*> contexts) const {
  KeyCombo combo;
  combo.vk = k.vk;
  combo.ctrl = k.ctrl;
  combo.shift = k.shift;
  combo.alt = k.alt;
  for (const char* ctx : contexts) {
    const std::vector<std::string> ids = keys_.actionsFor(ctx, combo);
    // An explicit override entered later in the cascade must win over an
    // inherited fixed binding, including a newly added default alternative.
    for (auto id = ids.rbegin(); id != ids.rend(); ++id) {
      if (const ActionInfo* info = actionByConfigKey(ctx, *id)) return info;
    }
  }
  return nullptr;
}

// Executes actions shared by Sound RTS and Classic controls from a single
// implementation (volume, speed, pause, speech backend, language, sounds,
// speech history, and missing-translation export). Keeping both layouts'
// ActionIds wired here eliminates code duplication while preserving each
// layout's independent default keys in [rts] and [classic].
// Returns true if `id` was handled, or false so the caller can dispatch it.
bool Session::executeCommonAction(ActionId id, bool repeat) {
  switch (id) {
    case ActionId::RtsSettingsVolumeUp:
    case ActionId::ClassicVolumeUp:
    case ActionId::RtsSettingsVolumeDown:
    case ActionId::ClassicVolumeDown: {
      const bool up = id == ActionId::RtsSettingsVolumeUp || id == ActionId::ClassicVolumeUp;
      ctx_.audio.setVolume(ctx_.audio.volume() + (up ? 0.1f : -0.1f));
      ctx_.config.set("volume", std::to_string(ctx_.audio.volume()));
      ctx_.saveConfig();
      ctx_.say("VOLUME", {arg(static_cast<int>(ctx_.audio.volume() * 100 + 0.5f))});
      ctx_.audio.menuMove();
      return true;
    }
    case ActionId::RtsSettingsFaster:
    case ActionId::ClassicFaster:
      changeSpeed(+1);
      return true;
    case ActionId::RtsSettingsSlower:
    case ActionId::ClassicSlower:
      changeSpeed(-1);
      return true;
    case ActionId::RtsSettingsPause:
    case ActionId::ClassicPause:
      if (!repeat) {
        setQuickLayer(QuickLayer::None);
        togglePause();
      }
      return true;
    case ActionId::RtsSettingsSpeech:
    case ActionId::ClassicSpeech: {
      const std::string label = ctx_.speech.cycle();
      ctx_.config.set("speech", ctx_.speech.currentId());
      ctx_.saveConfig();
      ctx_.say("SPEECH_SWITCHED", {label});
      return true;
    }
    case ActionId::RtsSettingsLanguage:
    case ActionId::ClassicLanguage:
      cycleLanguage();
      return true;
    case ActionId::RtsSettingsSounds:
    case ActionId::ClassicSounds: {
      const bool on = !ctx_.audio.enabled();
      ctx_.audio.setEnabled(on);
      ctx_.config.setBool("sounds", on);
      ctx_.saveConfig();
      ctx_.say(on ? "SOUNDS_ON" : "SOUNDS_OFF");
      return true;
    }
    case ActionId::RtsInfoRepeat:
    case ActionId::ClassicRepeat:
      ctx_.speech.repeatLast();
      return true;
    case ActionId::RtsInfoPrevious:
    case ActionId::ClassicPrevious:
      ctx_.speech.previous();
      return true;
    case ActionId::RtsSettingsMissingTranslations:
    case ActionId::ClassicMissingTranslations:
      writeMissingTranslations();
      return true;
    default:
      return false;
  }
}

// Resolves and dispatches a key press while Classic (BlindCraft) controls are
// active. Handles the reserved Escape key first (leaving category-select mode
// or silencing speech), then resolves the KeyEvent in cascade through the
// active submode context ([classic.select] or [classic.navigate]) before
// falling back to [classic]. Replay/observer permissions are enforced
// declaratively via ActionInfo::allowedInReplay before delegating to
// executeCommonAction() or executeClassicAction().
bool Session::classicKey(const KeyEvent& k) {
  if (k.vk == vkey::Escape) {
    if (mode_ != Mode::Navigate) setMode(Mode::Navigate);
    else ctx_.speech.stop();
    return true;
  }

  const char* subContext = mode_ == Mode::Select ? kContextClassicSelect : kContextClassicNavigate;
  const ActionInfo* info = resolveAction(k, {subContext, kContextClassic});
  if (!info) return false;

  if ((!Broodwar->self() || Broodwar->isReplay()) && !info->allowedInReplay) {
    ctx_.audio.error();
    ctx_.say("NOT_IN_REPLAY");
    return true;
  }

  if (executeCommonAction(info->id, k.repeat)) return true;
  return executeClassicAction(info->id);
}

// Dispatches every Classic-specific ActionId across [classic],
// [classic.navigate], and [classic.select]. Shared settings and speech history
// actions (pause, speed, volume, speech backend, language, sounds, repeat,
// previous, missing translations) are handled earlier by executeCommonAction().
bool Session::executeClassicAction(ActionId id) {
  auto handleBookmark = [&](int index, bool set) {
    const size_t i = static_cast<size_t>(index);
    if (set) {
      bookmarks_[i] = cursor_;
      bookmarkSet_[i] = true;
      ctx_.say("BOOKMARK_SET", {arg(index + 1)});
    } else if (bookmarkSet_[i]) {
      ctx_.say("BOOKMARK_JUMP", {arg(index + 1)});
      setCursor(bookmarks_[i], true, true);
    } else {
      ctx_.say("BOOKMARK_NOT_SET", {arg(index + 1)});
    }
  };

  // In Navigate mode, plain arrow keys jump to the next matching object when
  // a filter other than Filter::Map is active; otherwise they step 1 tile.
  auto moveNav = [&](int dx, int dy) {
    if (filter_ != Filter::Map) jumpInDirection(dx, dy);
    else moveCursor(dx, dy, 1);
  };

  auto stepCategory = [&](int dir) {
    if (categories_.empty()) {
      ctx_.say("NO_UNITS_AVAILABLE");
      return;
    }
    buildCategories();  // refresh: units die and get built all the time
    if (categories_.empty()) return;
    if (catIndex_ >= categories_.size()) catIndex_ = 0;
    catIndex_ = (catIndex_ + (dir > 0 ? 1 : categories_.size() - 1)) % categories_.size();
    unitIndex_ = 0;
    ctx_.audio.menuMove();
    speakCategoryUnit();
  };

  auto stepCategoryUnit = [&](int dir) {
    if (categories_.empty()) {
      ctx_.say("NO_UNITS_AVAILABLE");
      return;
    }
    if (catIndex_ >= categories_.size()) return;
    auto& units = categories_[catIndex_].units;
    if (units.empty()) return;
    const size_t before = unitIndex_;
    unitIndex_ = (unitIndex_ + (dir > 0 ? 1 : units.size() - 1)) % units.size();
    if ((dir > 0 && unitIndex_ < before) || (dir < 0 && unitIndex_ > before))
      ctx_.audio.menuWrap();
    else
      ctx_.audio.menuMove();
    speakCategoryUnit();
  };

  switch (id) {
    // ---- [classic] Map & modes ----
    case ActionId::ClassicToggleMode:
      setMode(mode_ == Mode::Navigate ? Mode::Select : Mode::Navigate);
      return true;
    case ActionId::ClassicModeNavigate:
      setMode(Mode::Navigate);
      return true;
    case ActionId::ClassicModeSelect:
      setMode(Mode::Select);
      return true;
    case ActionId::ClassicHome: {
      const TilePosition home = d_.home();
      if (home.isValid()) setCursor(TilePosition(home.x + 2, home.y + 1), true, true);
      return true;
    }
    case ActionId::ClassicLastAlert:
      if (lastAlert_.isValid()) setCursor(lastAlert_, true, true);
      else ctx_.say("NO_ALERT");
      return true;
    case ActionId::ClassicCycleFilter:
      cycleFilter();
      return true;
    case ActionId::ClassicBookmark1Go: handleBookmark(0, false); return true;
    case ActionId::ClassicBookmark1Set: handleBookmark(0, true); return true;
    case ActionId::ClassicBookmark2Go: handleBookmark(1, false); return true;
    case ActionId::ClassicBookmark2Set: handleBookmark(1, true); return true;
    case ActionId::ClassicBookmark3Go: handleBookmark(2, false); return true;
    case ActionId::ClassicBookmark3Set: handleBookmark(2, true); return true;

    // ---- [classic] Units & control groups 0..9 ----
    case ActionId::ClassicClearSelection: clearSelection(); return true;
    case ActionId::ClassicGroup0Recall: recallGroup(0); return true;
    case ActionId::ClassicGroup0Set: setGroup(0); return true;
    case ActionId::ClassicGroup0Add: addToGroup(0); return true;
    case ActionId::ClassicGroup1Recall: recallGroup(1); return true;
    case ActionId::ClassicGroup1Set: setGroup(1); return true;
    case ActionId::ClassicGroup1Add: addToGroup(1); return true;
    case ActionId::ClassicGroup2Recall: recallGroup(2); return true;
    case ActionId::ClassicGroup2Set: setGroup(2); return true;
    case ActionId::ClassicGroup2Add: addToGroup(2); return true;
    case ActionId::ClassicGroup3Recall: recallGroup(3); return true;
    case ActionId::ClassicGroup3Set: setGroup(3); return true;
    case ActionId::ClassicGroup3Add: addToGroup(3); return true;
    case ActionId::ClassicGroup4Recall: recallGroup(4); return true;
    case ActionId::ClassicGroup4Set: setGroup(4); return true;
    case ActionId::ClassicGroup4Add: addToGroup(4); return true;
    case ActionId::ClassicGroup5Recall: recallGroup(5); return true;
    case ActionId::ClassicGroup5Set: setGroup(5); return true;
    case ActionId::ClassicGroup5Add: addToGroup(5); return true;
    case ActionId::ClassicGroup6Recall: recallGroup(6); return true;
    case ActionId::ClassicGroup6Set: setGroup(6); return true;
    case ActionId::ClassicGroup6Add: addToGroup(6); return true;
    case ActionId::ClassicGroup7Recall: recallGroup(7); return true;
    case ActionId::ClassicGroup7Set: setGroup(7); return true;
    case ActionId::ClassicGroup7Add: addToGroup(7); return true;
    case ActionId::ClassicGroup8Recall: recallGroup(8); return true;
    case ActionId::ClassicGroup8Set: setGroup(8); return true;
    case ActionId::ClassicGroup8Add: addToGroup(8); return true;
    case ActionId::ClassicGroup9Recall: recallGroup(9); return true;
    case ActionId::ClassicGroup9Set: setGroup(9); return true;
    case ActionId::ClassicGroup9Add: addToGroup(9); return true;

    // ---- [classic] Orders & menus ----
    case ActionId::ClassicActionMenu: openActionMenu(); return true;
    case ActionId::ClassicBuildMenu: openBuildMenu(); return true;
    case ActionId::ClassicProductionMenu: openProductionMenu(); return true;
    case ActionId::ClassicCmdAttack: command('A', false); return true;
    case ActionId::ClassicCmdAttackQueue: command('A', true); return true;
    case ActionId::ClassicCmdMove: command('M', false); return true;
    case ActionId::ClassicCmdMoveQueue: command('M', true); return true;
    case ActionId::ClassicCmdStop: command('S', false); return true;
    case ActionId::ClassicCmdStopQueue: command('S', true); return true;
    case ActionId::ClassicCmdPatrol: command('P', false); return true;
    case ActionId::ClassicCmdPatrolQueue: command('P', true); return true;
    case ActionId::ClassicCmdSmart: command('G', false); return true;
    case ActionId::ClassicCmdSmartQueue: command('G', true); return true;
    case ActionId::ClassicCmdHold: command('D', false); return true;
    case ActionId::ClassicCmdHoldQueue: command('D', true); return true;

    // ---- [classic] Information & Classic-only settings ----
    case ActionId::ClassicHelp:
      help();
      return true;
    case ActionId::ClassicResources: speakResources(); return true;
    case ActionId::ClassicProduction: speakProduction(); return true;
    case ActionId::ClassicEnemies: speakEnemies(); return true;
    case ActionId::ClassicLocation: speakLocation(); return true;
    case ActionId::ClassicDescribe: describeCursor(true); return true;
    case ActionId::ClassicSelection: speakSelection(); return true;
    case ActionId::ClassicCoords: {
      const bool on = !ctx_.config.getBool("speak_coordinates", false);
      ctx_.config.setBool("speak_coordinates", on);
      ctx_.saveConfig();
      ctx_.say(on ? "COORDS_ON" : "COORDS_OFF");
      return true;
    }

    // ---- [classic.navigate] Navigate submode ----
    case ActionId::ClassicNavNorth: moveNav(0, -1); return true;
    case ActionId::ClassicNavSouth: moveNav(0, 1); return true;
    case ActionId::ClassicNavWest: moveNav(-1, 0); return true;
    case ActionId::ClassicNavEast: moveNav(1, 0); return true;
    case ActionId::ClassicNavFastNorth: moveCursor(0, -1, 8); return true;
    case ActionId::ClassicNavFastSouth: moveCursor(0, 1, 8); return true;
    case ActionId::ClassicNavFastWest: moveCursor(-1, 0, 8); return true;
    case ActionId::ClassicNavFastEast: moveCursor(1, 0, 8); return true;
    case ActionId::ClassicNavJumpNorth: jumpInDirection(0, -1); return true;
    case ActionId::ClassicNavJumpSouth: jumpInDirection(0, 1); return true;
    case ActionId::ClassicNavJumpWest: jumpInDirection(-1, 0); return true;
    case ActionId::ClassicNavJumpEast: jumpInDirection(1, 0); return true;
    case ActionId::ClassicNavSelectUnit: toggleSelect(unitAtCursor()); return true;
    case ActionId::ClassicNavSelectSameType: selectSameTypeNearCursor(); return true;
    case ActionId::ClassicNavCycleUnitNext: cycleUnitAtCursor(1); return true;
    case ActionId::ClassicNavCycleUnitPrev: cycleUnitAtCursor(-1); return true;
    case ActionId::ClassicNavFilterPrev: cycleFilterList(-1); return true;
    case ActionId::ClassicNavFilterNext: cycleFilterList(1); return true;

    // ---- [classic.select] Category-select submode ----
    case ActionId::ClassicSelectPrevCategory: stepCategory(-1); return true;
    case ActionId::ClassicSelectNextCategory: stepCategory(1); return true;
    case ActionId::ClassicSelectPrevUnit: stepCategoryUnit(-1); return true;
    case ActionId::ClassicSelectNextUnit: stepCategoryUnit(1); return true;
    case ActionId::ClassicSelectToggleUnit: {
      if (categories_.empty() || catIndex_ >= categories_.size()) return true;
      auto& units = categories_[catIndex_].units;
      if (unitIndex_ < units.size()) toggleSelect(units[unitIndex_]);
      return true;
    }
    case ActionId::ClassicSelectAddCategory: {
      if (categories_.empty() || catIndex_ >= categories_.size()) return true;
      int added = 0;
      for (Unit u : categories_[catIndex_].units) {
        if (u->exists() &&
            std::find(selection_.begin(), selection_.end(), u) == selection_.end()) {
          selection_.push_back(u);
          ++added;
        }
      }
      ctx_.audio.select();
      ctx_.say("CATEGORY_ADDED", {arg(added), categories_[catIndex_].label,
                                  arg(static_cast<int>(selection_.size()))});
      return true;
    }

    default:
      return false;
  }
}

void Session::help() {
  if (mode_ == Mode::Select) ctx_.say("HELP_SELECTION");
  else ctx_.say("HELP_NAVIGATION");
  ctx_.announce("HELP_GLOBAL");
  ctx_.announce("HELP_REPORT");
}

} // namespace bc
