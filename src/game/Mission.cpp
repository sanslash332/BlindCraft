// SPDX-License-Identifier: MIT
//
// What the mission is waiting for. Campaign missions tell you what to do in
// text on the screen ("Click on the minerals") and go on when their
// triggers' conditions hold. BlindCraft reads the triggers from the map,
// matches the text StarCraft shows to the trigger that showed it, and says
// what the next step's conditions are, in words that don't depend on the
// mouse: "bring 1 SCV to Mineral Field". It also says a multi-line message
// whole, once, rather than line by line.
#include <algorithm>
#include <cctype>

#include "../core/Text.h"
#include "../platform/Dialogs.h"
#include "../platform/Mpq.h"
#include "Session.h"

using namespace BWAPI;

namespace bc {

namespace {

std::string lowerAscii(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool isText(const TrigAction& a) {
  return (a.type == ActType::DisplayText || a.type == ActType::Transmission) && a.text != 0;
}

std::string clock(int seconds) {
  return std::to_string(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") + std::to_string(seconds % 60);
}

}  // namespace

// Reads scenario.chk: from the map file, or for the campaigns, from the
// game's archives, where each mission is a folder such as
// campaign\terran\tutorial.
void Session::loadMission() {
  mission_ = MissionScript();
  missionSource_.clear();
  missionTried_.clear();
  missionKeys_.clear();
  missionSeen_.clear();
  missionLast_ = -1;
  joinedKey_.clear();
  joinUntilMs_ = 0;
  recentLines_.clear();
  const std::string path = Broodwar->mapPathName();
  if (path.empty()) return;
  std::string chk;
  const bool absolute = path.size() > 2 && (path[1] == ':' || (path[0] == '\\' && path[1] == '\\'));
  const std::string full = absolute || ctx_.scDir.empty() ? path : ctx_.scDir + "\\" + path;
  {
    MpqArchive map;
    if (map.open(full) && map.read("staredit\\scenario.chk", 8 * 1024 * 1024, chk)) missionSource_ = full;
  }
  if (chk.empty() && !ctx_.scDir.empty()) {
    std::string inner = path;
    const size_t c = lowerAscii(inner).find("campaign\\");
    if (c != std::string::npos) inner = inner.substr(c);
    while (!inner.empty() && (inner.back() == '\\' || inner.back() == '/')) inner.pop_back();
    // StarCraft's own order; installs made from the CDs keep the missions
    // in the disc archives (StarCraft.mpq, BroodWar.mpq) instead.
    for (const char* file : {"patch_rt.mpq", "BrooDat.mpq", "StarDat.mpq", "BroodWar.mpq", "StarCraft.mpq"}) {
      MpqArchive a;
      if (!a.open(ctx_.scDir + "\\" + file)) {
        missionTried_ += std::string(missionTried_.empty() ? "" : "; ") + file + " not opened";
        continue;
      }
      missionTried_ += std::string(missionTried_.empty() ? "" : "; ") + file + " opened";
      for (const std::string& name : {inner + "\\staredit\\scenario.chk", inner}) {
        // (An archive inside the archive isn't a scenario.chk.)
        if (a.read(name, 8 * 1024 * 1024, chk) && chk.size() >= 8 && chk.compare(0, 3, "MPQ") != 0) {
          missionSource_ = std::string(file) + ": " + name;
          break;
        }
        chk.clear();
      }
      if (!chk.empty()) break;
      missionTried_ += ", mission not in it";
    }
  }
  if (chk.empty()) {
    ctx_.note("mission", "no scenario.chk found for " + path + " (" + missionTried_ + ")");
    return;
  }
  mission_ = parseMissionScript(chk);
  missionSeen_.assign(mission_.triggers.size(), false);
  for (const Trigger& t : mission_.triggers) {
    std::string keys;
    for (const TrigAction& a : t.actions)
      if (isText(a)) keys += matchKey(cleanGameText(mission_.string(a.text))) + "|";
    missionKeys_.push_back(keys);
  }
  ctx_.note("mission", std::to_string(mission_.triggers.size()) + " triggers from " + missionSource_);
}

int Session::missionPlayer() const {
  Player me = Broodwar->self();
  return me ? me->getID() : -1;
}

// A line StarCraft wrote. False: don't say it (it was said as part of a
// whole message). `say` may become the whole message.
bool Session::missionHeard(const std::string& line, std::string& say) {
  say = line;
  const std::string key = matchKey(line);
  recentLines_.erase(std::remove_if(recentLines_.begin(), recentLines_.end(),
                                    [this](const auto& r) { return ctx_.nowMs - r.second > 3000; }),
                     recentLines_.end());
  if (key.empty()) return true;
  if (ctx_.nowMs < joinUntilMs_ && key.size() >= 4 && joinedKey_.find(key) != std::string::npos) return false;
  if (key.size() < 6 || mission_.empty()) {
    recentLines_.push_back({key, ctx_.nowMs});
    return true;
  }
  const int me = missionPlayer();
  // The trigger that shows this: one not seen yet after the last one, else
  // any not seen, else one seen before (a hint repeated).
  int found = -1, foundAny = -1, foundSeen = -1;
  for (size_t i = 0; i < mission_.triggers.size(); ++i) {
    if (missionKeys_[i].find(key) == std::string::npos || !mission_.runsFor(mission_.triggers[i], me)) continue;
    if (missionSeen_[i]) {
      if (foundSeen < 0) foundSeen = static_cast<int>(i);
    } else if (static_cast<int>(i) > missionLast_) {
      found = static_cast<int>(i);
      break;
    } else if (foundAny < 0) {
      foundAny = static_cast<int>(i);
    }
  }
  if (found < 0) found = foundAny >= 0 ? foundAny : foundSeen;
  if (found < 0) {
    recentLines_.push_back({key, ctx_.nowMs});
    return true;
  }
  missionSeen_[static_cast<size_t>(found)] = true;
  missionLast_ = found;
  ctx_.note("mission", "text from trigger " + std::to_string(found));
  // The whole message this line belongs to, lines joined into sentences,
  // without the lines just said on their own ("TIP").
  for (const TrigAction& a : mission_.triggers[static_cast<size_t>(found)].actions) {
    if (!isText(a)) continue;
    const std::string text = cleanGameText(mission_.string(a.text));
    if (matchKey(text).find(key) == std::string::npos) continue;
    std::vector<std::string> parts;
    for (size_t from = 0; from <= text.size();) {
      const size_t end = std::min(text.find('\n', from), text.size());
      const std::string part = trim(text.substr(from, end - from));
      if (!part.empty()) parts.push_back(part);
      from = end + 1;
    }
    size_t first = 0;
    while (first < parts.size() && matchKey(parts[first]) != key &&
           std::any_of(recentLines_.begin(), recentLines_.end(),
                       [&](const auto& r) { return r.first == matchKey(parts[first]); }))
      ++first;
    std::string whole;
    for (size_t i = first; i < parts.size(); ++i) {
      if (!whole.empty()) {
        const char last = whole.back();
        const unsigned char next = static_cast<unsigned char>(parts[i][0]);
        const bool sentenceEnds = last == '.' || last == '!' || last == '?' || last == ':' || last == ',';
        whole += sentenceEnds || std::islower(next) || parts[i][0] == '-' ? " " : ". ";
      }
      whole += parts[i];
    }
    if (!whole.empty()) say = whole;
    joinedKey_ = matchKey(text);
    joinUntilMs_ = ctx_.nowMs + 8000;
    break;
  }
  recentLines_.push_back({key, ctx_.nowMs});
  return true;
}

std::string Session::missionUnits(uint16_t unit, uint32_t n) const {
  const int count = static_cast<int>(std::min<uint32_t>(n, 100000));
  if (unit < 228) {
    const UnitType t(unit);
    return count == 1 ? ctx_.t("COUNTED", {"1", d_.name(t)}) : d_.counted(t, count);
  }
  const char* key = unit == 231 ? "W_BUILDING" : unit == 232 ? "W_FACTORY" : "W_UNIT";
  return count == 1 ? ctx_.t("COUNTED", {"1", ctx_.t(key)}) : d_.counted(ctx_.t(key), count);
}

std::string Session::missionCompare(uint8_t comparison, const std::string& what) const {
  return ctx_.t(comparison == 1 ? "CMP_AT_MOST" : comparison == 10 ? "CMP_EXACTLY" : "CMP_AT_LEAST", {what});
}

// How many units of a trigger's type a player has (completed), anywhere or
// in a box of pixels.
int Session::missionCount(Player p, uint16_t unit, const MapLocation* in) const {
  if (!p) return 0;
  int n = 0;
  auto counts = [unit](Unit u) {
    if (!u->isCompleted()) return false;
    const UnitType t = u->getType();
    if (unit < 228) return t == UnitType(unit);
    if (unit == 230) return !t.isBuilding();
    if (unit == 231) return t.isBuilding();
    if (unit == 232) return t.isBuilding() && t.canProduce();
    return true;
  };
  if (in) {
    for (Unit u : Broodwar->getUnitsInRectangle(Position(in->left, in->top), Position(in->right, in->bottom)))
      if (u->getPlayer() == p && counts(u)) ++n;
  } else {
    for (Unit u : p->getUnits())
      if (counts(u)) ++n;
  }
  return n;
}

// One condition in words, with how far along you are where BlindCraft can
// see it. Empty for the conditions that are the mission's own bookkeeping
// (switches, "always", death counters).
std::string Session::missionCondition(const TrigCondition& c, TilePosition& go) const {
  const int me = missionPlayer();
  Player self = Broodwar->self();
  // Whose condition it is: yours, or another player's (named).
  Player who = nullptr;
  std::string whoName;
  if (mission_.groupHas(c.player, me)) {
    who = self;
  } else if (c.player < 12) {
    who = Broodwar->getPlayer(static_cast<int>(c.player));
    whoName = who ? who->getName() : "?";
  } else if (c.player == PlayerGroup::Foes || c.player == 26) {  // 26: non-allied victory players
    whoName = ctx_.t("W_WHO_FOES");
  } else if (c.player == PlayerGroup::Allies) {
    whoName = ctx_.t("W_WHO_ALLIES");
  } else {
    whoName = "?";
  }
  const MapLocation* loc = c.location >= 1 && c.location <= mission_.locations.size()
                               ? &mission_.locations[c.location - 1]
                               : nullptr;
  auto place = [&]() {
    if (!loc) return std::string("?");
    std::string name = cleanGameText(mission_.string(loc->name));
    const TilePosition centre((loc->left + loc->right) / 64, (loc->top + loc->bottom) / 64);
    go = centre;
    const std::string at = rts_ ? ctx_.t("W_SQUARE", {squareName(centre.x / squareSize(), centre.y / squareSize())})
                                : d_.where(centre);
    // "Anywhere" covers the whole map: no place to name.
    if (loc->right - loc->left >= mapW_ * 32 - 32 && loc->bottom - loc->top >= mapH_ * 32 - 32) {
      go = TilePositions::Invalid;
      return ctx_.t("W_ANYWHERE");
    }
    return name.empty() ? at : ctx_.t("W_PLACE", {name, at});
  };
  auto now = [&](int have, bool done) {
    return done ? ctx_.t("W_DONE") : ctx_.t("W_NOW", {arg(have)});
  };
  auto holds = [&](int have) {
    return c.comparison == 1 ? have <= static_cast<int>(c.number)
           : c.comparison == 10 ? have == static_cast<int>(c.number)
                                : have >= static_cast<int>(c.number);
  };
  std::string s;
  switch (c.type) {
    case CondType::Command: {
      const int have = missionCount(who, c.unit, nullptr);
      s = ctx_.t("W_COMMAND", {missionCompare(c.comparison, missionUnits(c.unit, c.number))});
      if (who) s += " " + now(have, holds(have));
      break;
    }
    case CondType::Bring: {
      const int have = missionCount(who, c.unit, loc);
      s = ctx_.t("W_BRING", {missionCompare(c.comparison, missionUnits(c.unit, c.number)), place()});
      if (who) s += " " + now(have, holds(have));
      break;
    }
    case CondType::Accumulate: {
      const char* res = c.resource == 1 ? "W_GAS" : c.resource == 2 ? "W_ORE_GAS" : "W_ORE";
      const int have = !who ? 0 : c.resource == 1 ? who->gas() : c.resource == 2 ? who->minerals() + who->gas()
                                                                                 : who->minerals();
      s = ctx_.t("W_ACCUMULATE", {missionCompare(c.comparison, std::to_string(c.number)), ctx_.t(res)});
      if (who) s += " " + now(have, holds(have));
      break;
    }
    case CondType::Kill: {
      int have = 0;
      if (who) {
        const UnitType t = c.unit < 228 ? UnitType(c.unit) : c.unit == 230 ? UnitTypes::Men
                           : c.unit == 231 ? UnitTypes::Buildings : c.unit == 232 ? UnitTypes::Factories
                                                                    : UnitTypes::AllUnits;
        have = who->killedUnitCount(t);
      }
      s = ctx_.t("W_KILL", {missionCompare(c.comparison, missionUnits(c.unit, c.number))});
      if (who) s += " " + now(have, holds(have));
      break;
    }
    case CondType::ElapsedTime: {
      const int left = static_cast<int>(c.number) - Broodwar->elapsedTime();
      if (c.comparison == 1) return {};  // "before this time": nothing to wait for
      return left > 0 ? ctx_.t("W_TIME", {clock(left)}) : std::string();
    }
    case CondType::Countdown:
      return ctx_.t("W_TIMER", {clock(static_cast<int>(c.number)), clock(Broodwar->countdownTimer())});
    case CondType::Opponents:
      s = ctx_.t("W_OPPONENTS", {missionCompare(c.comparison, std::to_string(c.number))});
      break;
    case CondType::CommandMost: case CondType::CommandMostAt: case CondType::CommandLeast:
    case CondType::CommandLeastAt: case CondType::MostKills: case CondType::LeastKills:
    case CondType::HighestScore: case CondType::LowestScore: case CondType::MostResources:
    case CondType::LeastResources: case CondType::Score:
      s = ctx_.t("W_OTHER", {condTypeName(c.type)});
      break;
    default:
      return {};  // switches, always, never, deaths: the mission's own bookkeeping
  }
  if (!whoName.empty()) s = ctx_.t("W_WHO", {whoName, s});
  return s;
}

// What the mission waits for next, in one sentence; `go` gets a place to
// go to when the step is bringing units somewhere.
std::string Session::missionWaiting(TilePosition* goOut) {
  // StarCraft shows a mission's countdown at the top of the screen.
  const int countdown = Broodwar->countdownTimer();
  const std::string timer = countdown > 0 ? ctx_.t("MISSION_COUNTDOWN", {clock(countdown)}) + " " : std::string();
  return timer + missionSteps(goOut);
}

std::string Session::missionSteps(TilePosition* goOut) {
  if (goOut) *goOut = TilePositions::Invalid;
  if (mission_.empty()) return ctx_.t("MISSION_NO_SCRIPT");
  const int me = missionPlayer();
  const auto& tr = mission_.triggers;
  auto sets = [](const Trigger& t, uint8_t sw, bool on) {
    for (const TrigAction& a : t.actions)
      if (a.type == ActType::SetSwitch && a.number == sw &&
          (a.modifier == 6 || a.modifier == 11 || a.modifier == (on ? 4 : 5)))
        return true;
    return false;
  };
  // A step: a trigger for you, not run yet, that the last text's trigger
  // enabled (by setting a switch it needs); else the next one in the map
  // that says something or ends the mission.
  std::vector<size_t> steps;
  if (missionLast_ >= 0) {
    const Trigger& last = tr[static_cast<size_t>(missionLast_)];
    for (size_t i = 0; i < tr.size(); ++i) {
      if (static_cast<int>(i) == missionLast_ || missionSeen_[i] || !mission_.runsFor(tr[i], me)) continue;
      for (const TrigCondition& c : tr[i].conditions)
        if (c.type == CondType::Switch && sets(last, c.resource, c.comparison == 2)) {
          steps.push_back(i);
          break;
        }
      if (steps.size() >= 4) break;  // enough to say; keeps the search short
    }
  }
  if (steps.empty()) {
    for (size_t i = static_cast<size_t>(missionLast_ + 1); i < tr.size(); ++i) {
      if (missionSeen_[i] || !mission_.runsFor(tr[i], me)) continue;
      const bool says = std::any_of(tr[i].actions.begin(), tr[i].actions.end(), [](const TrigAction& a) {
        return isText(a) || a.type == ActType::Victory;
      });
      if (says) {
        steps.push_back(i);
        break;
      }
    }
  }
  std::vector<std::string> parts;
  bool victory = false;
  for (size_t i : steps) {
    // Conditions only the mission sees (a switch) may wait on another
    // trigger: describe that one's instead.
    std::vector<const Trigger*> look{&tr[i]};
    for (const TrigCondition& c : tr[i].conditions) {
      if (c.type != CondType::Switch) continue;
      for (size_t j = 0; j < tr.size(); ++j)
        if (j != i && !missionSeen_[j] && mission_.runsFor(tr[j], me) && sets(tr[j], c.resource, c.comparison == 2) &&
            std::find(look.begin(), look.end(), &tr[j]) == look.end())
          look.push_back(&tr[j]);
    }
    for (const Trigger* t : look) {
      for (const TrigCondition& c : t->conditions) {
        TilePosition go = TilePositions::Invalid;
        const std::string s = missionCondition(c, go);
        if (s.empty() || std::find(parts.begin(), parts.end(), s) != parts.end()) continue;
        parts.push_back(s);
        if (goOut && !goOut->isValid() && go.isValid()) *goOut = go;
      }
      for (const TrigAction& a : t->actions) victory |= a.type == ActType::Victory;
    }
    if (parts.size() >= 6) break;
  }
  if (parts.empty()) return ctx_.t(steps.empty() ? "MISSION_UNKNOWN" : "MISSION_BY_ITSELF");
  std::string joined;
  for (size_t i = 0; i < parts.size(); ++i) joined = i ? ctx_.t("W_AND", {joined, parts[i]}) : parts[i];
  return ctx_.t(victory ? "MISSION_TO_WIN" : "MISSION_WAITING", {joined});
}

void Session::speakMissionWaiting() { ctx_.sayText(missionWaiting(nullptr)); }

// For bug reports: the triggers that run for you, in the editor's terms.
std::string Session::missionReport() {
  std::string r = "Map path " + Broodwar->mapPathName() + "; read from " +
                  (missionSource_.empty() ? std::string("nowhere") : missionSource_) + "; " +
                  std::to_string(mission_.triggers.size()) + " triggers, " +
                  std::to_string(mission_.locations.size()) + " locations; you are player " +
                  std::to_string(missionPlayer()) + "; last text from trigger " + std::to_string(missionLast_) + "\n";
  if (!missionTried_.empty()) r += "Archives tried: " + missionTried_ + "\n";
  if (mission_.empty()) return r;
  r += "Waiting for: " + missionWaiting(nullptr) + "\n";
  const int me = missionPlayer();
  int shown = 0;
  for (size_t i = 0; i < mission_.triggers.size() && shown < 250; ++i) {
    const Trigger& t = mission_.triggers[i];
    if (!mission_.runsFor(t, me)) continue;
    ++shown;
    r += "#" + std::to_string(i) + (missionSeen_[i] ? " (seen)" : "") + " if";
    for (const TrigCondition& c : t.conditions) {
      r += " " + std::string(condTypeName(c.type)) + "(p" + std::to_string(c.player) + " u" + std::to_string(c.unit) +
           " n" + std::to_string(c.number) + " cmp" + std::to_string(c.comparison) + " res" +
           std::to_string(c.resource) + " loc" + std::to_string(c.location) + ")";
    }
    r += " then";
    for (const TrigAction& a : t.actions) {
      r += " " + std::string(actTypeName(a.type));
      if (a.type == ActType::SetSwitch) r += "(" + std::to_string(a.number) + "," + std::to_string(a.modifier) + ")";
      else if (a.type == ActType::Wait) r += "(" + std::to_string(a.time) + "ms)";
      else if (isText(a)) {
        std::string text = cleanGameText(mission_.string(a.text));
        std::replace(text.begin(), text.end(), '\n', '/');
        if (text.size() > 70) text = sanitizeForSpeech(text, 70) + "...";
        r += "(\"" + text + "\")";
      }
    }
    r += "\n";
  }
  return r;
}

} // namespace bc
