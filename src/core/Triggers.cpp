// SPDX-License-Identifier: MIT
#include "Triggers.h"

namespace bc {

namespace {
uint32_t u32(const std::string& d, size_t at) {
  return static_cast<uint32_t>(static_cast<unsigned char>(d[at])) |
         static_cast<uint32_t>(static_cast<unsigned char>(d[at + 1])) << 8 |
         static_cast<uint32_t>(static_cast<unsigned char>(d[at + 2])) << 16 |
         static_cast<uint32_t>(static_cast<unsigned char>(d[at + 3])) << 24;
}
uint16_t u16(const std::string& d, size_t at) {
  return static_cast<uint16_t>(static_cast<unsigned char>(d[at]) | static_cast<unsigned char>(d[at + 1]) << 8);
}
uint8_t u8(const std::string& d, size_t at) { return static_cast<uint8_t>(d[at]); }

constexpr size_t kTrigger = 2400, kCondition = 20, kAction = 32;
constexpr size_t kMaxTriggers = 20000;  // real maps have hundreds at most
}  // namespace

MissionScript parseMissionScript(const std::string& d) {
  MissionScript m;
  std::string trig, mrgn, forc;
  size_t pos = 0;
  int sections = 0;
  while (pos + 8 <= d.size() && sections < 10000) {
    const std::string tag = d.substr(pos, 4);
    uint32_t size = u32(d, pos + 4);
    pos += 8;
    if (size > d.size() - pos) size = static_cast<uint32_t>(d.size() - pos);
    // Later copies replace earlier ones, as in the game; TRIG sections add up.
    if (tag == "TRIG") trig.append(d, pos, size);
    else if (tag == "MRGN") mrgn.assign(d, pos, size);
    else if (tag == "FORC") forc.assign(d, pos, size);
    else if (tag == "STR ") m.str.assign(d, pos, size);
    pos += size;
    ++sections;
  }
  for (size_t at = 0; at + kTrigger <= trig.size() && m.triggers.size() < kMaxTriggers; at += kTrigger) {
    Trigger t;
    for (size_t i = 0; i < 16; ++i) {
      const size_t c = at + i * kCondition;
      TrigCondition k;
      k.location = u32(trig, c);
      k.player = u32(trig, c + 4);
      k.number = u32(trig, c + 8);
      k.unit = u16(trig, c + 12);
      k.comparison = u8(trig, c + 14);
      k.type = u8(trig, c + 15);
      k.resource = u8(trig, c + 16);
      k.flags = u8(trig, c + 17);
      if (k.type == CondType::None) break;  // the list ends at the first empty slot
      if (k.flags & 0x02) continue;         // disabled in the editor
      t.conditions.push_back(k);
    }
    for (size_t i = 0; i < 64; ++i) {
      const size_t a = at + 16 * kCondition + i * kAction;
      TrigAction k;
      k.location = u32(trig, a);
      k.text = u32(trig, a + 4);
      k.wav = u32(trig, a + 8);
      k.time = u32(trig, a + 12);
      k.player = u32(trig, a + 16);
      k.number = u32(trig, a + 20);
      k.unit = u16(trig, a + 24);
      k.type = u8(trig, a + 26);
      k.modifier = u8(trig, a + 27);
      k.flags = u8(trig, a + 28);
      if (k.type == 0) break;
      if (k.flags & 0x02) continue;
      t.actions.push_back(k);
    }
    const size_t tail = at + 16 * kCondition + 64 * kAction;
    t.flags = u32(trig, tail);
    for (size_t i = 0; i < 28; ++i) t.players[i] = u8(trig, tail + 4 + i);
    m.triggers.push_back(std::move(t));
  }
  for (size_t at = 0; at + 20 <= mrgn.size() && m.locations.size() < 255; at += 20) {
    MapLocation l;
    l.left = static_cast<int>(u32(mrgn, at));
    l.top = static_cast<int>(u32(mrgn, at + 4));
    l.right = static_cast<int>(u32(mrgn, at + 8));
    l.bottom = static_cast<int>(u32(mrgn, at + 12));
    l.name = u16(mrgn, at + 16);
    m.locations.push_back(l);
  }
  for (size_t i = 0; i < 8 && i < forc.size(); ++i) m.force[i] = static_cast<uint8_t>(u8(forc, i) & 3);
  return m;
}

std::string MissionScript::string(uint32_t number) const {
  if (number < 1 || str.size() < 2) return {};
  const uint16_t count = u16(str, 0);
  if (number > count || 2u + 2u * number > str.size()) return {};
  const uint16_t off = u16(str, 2 * number);
  if (off >= str.size()) return {};
  const size_t end = str.find('\0', off);
  return str.substr(off, (end == std::string::npos ? str.size() : end) - off);
}

bool MissionScript::runsFor(const Trigger& t, int player) const {
  if (player < 0 || player > 11) return false;
  if (t.players[static_cast<size_t>(player)] || t.players[PlayerGroup::AllPlayers]) return true;
  return player < 8 && t.players[PlayerGroup::Force1 + force[static_cast<size_t>(player)]];
}

bool MissionScript::groupHas(uint32_t group, int player) const {
  if (group == PlayerGroup::CurrentPlayer || group == PlayerGroup::AllPlayers) return true;
  if (group < 12) return static_cast<int>(group) == player;
  if (group >= PlayerGroup::Force1 && group < PlayerGroup::Force1 + 4 && player >= 0 && player < 8)
    return force[static_cast<size_t>(player)] == group - PlayerGroup::Force1;
  return false;
}

std::string matchKey(const std::string& text) {
  std::string k;
  k.reserve(text.size());
  for (char ch : text) {
    const unsigned char c = static_cast<unsigned char>(ch);
    if (c >= 'A' && c <= 'Z') k.push_back(static_cast<char>(c - 'A' + 'a'));
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0x80) k.push_back(ch);
  }
  return k;
}

const char* condTypeName(uint8_t type) {
  static const char* const names[] = {"None", "Countdown", "Command", "Bring", "Accumulate", "Kill", "CommandMost",
                                      "CommandMostAt", "MostKills", "HighestScore", "MostResources", "Switch",
                                      "ElapsedTime", "Briefing", "Opponents", "Deaths", "CommandLeast",
                                      "CommandLeastAt", "LeastKills", "LowestScore", "LeastResources", "Score",
                                      "Always", "Never"};
  return type < sizeof(names) / sizeof(names[0]) ? names[type] : "Unknown";
}

const char* actTypeName(uint8_t type) {
  static const char* const names[] = {
      "None", "Victory", "Defeat", "Preserve", "Wait", "PauseGame", "UnpauseGame", "Transmission", "PlayWav",
      "DisplayText", "CenterView", "CreateUnitWithProperties", "SetObjectives", "SetSwitch", "SetCountdown",
      "RunAIScript", "RunAIScriptAt", "LeaderboardControl", "LeaderboardControlAt", "LeaderboardResources",
      "LeaderboardKills", "LeaderboardPoints", "KillUnit", "KillUnitAt", "RemoveUnit", "RemoveUnitAt",
      "SetResources", "SetScore", "MinimapPing", "TalkingPortrait", "MuteUnitSpeech", "UnmuteUnitSpeech",
      "LeaderboardComputers", "LeaderboardGoalControl", "LeaderboardGoalControlAt", "LeaderboardGoalResources",
      "LeaderboardGoalKills", "LeaderboardGoalPoints", "MoveLocation", "MoveUnit", "LeaderboardGreed",
      "SetNextScenario", "SetDoodadState", "SetInvincibility", "CreateUnit", "SetDeaths", "Order", "Comment",
      "GiveUnits", "ModifyHitPoints", "ModifyEnergy", "ModifyShields", "ModifyResources", "ModifyHangar",
      "PauseTimer", "UnpauseTimer", "Draw", "SetAlliance", "DisableDebug", "EnableDebug"};
  return type < sizeof(names) / sizeof(names[0]) ? names[type] : "Unknown";
}

} // namespace bc
