// BlindCraft - a map's triggers, read from scenario.chk.
// SPDX-License-Identifier: MIT
//
// The campaigns run on triggers: "when these conditions hold for this
// player, do these actions" (show text, set a switch, win). BWAPI can't
// see them, so BlindCraft reads them from the map to tell you what a
// mission is waiting for. The sections used:
//   TRIG  2400 bytes a trigger: 16 conditions of 20 bytes, 64 actions of
//         32 bytes, 4 bytes of flags, 28 bytes saying whom it runs for
//   MRGN  locations, 20 bytes each: left, top, right, bottom (pixels),
//         the name's string number
//   FORC  the force (0-3) of players 1 to 8
//   STR   the string table
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bc {

struct TrigCondition {
  uint32_t location = 0;  // 1-based, 0 = none
  uint32_t player = 0;    // a player group (see PlayerGroup)
  uint32_t number = 0;
  uint16_t unit = 0;      // unit type, or 229 any unit, 230 men, 231 buildings, 232 factories
  uint8_t comparison = 0; // 0 at least, 1 at most, 10 exactly; switches: 2 set, 3 cleared
  uint8_t type = 0;       // see CondType
  uint8_t resource = 0;   // accumulate: 0 minerals, 1 gas, 2 both; switch: its number
  uint8_t flags = 0;
};

struct TrigAction {
  uint32_t location = 0;
  uint32_t text = 0;    // string number
  uint32_t wav = 0;
  uint32_t time = 0;    // milliseconds
  uint32_t player = 0;
  uint32_t number = 0;  // second group, switch number, amount...
  uint16_t unit = 0;
  uint8_t type = 0;     // see ActType
  uint8_t modifier = 0; // switches: 4 set, 5 clear, 6 toggle, 11 randomize
  uint8_t flags = 0;
};

struct Trigger {
  std::vector<TrigCondition> conditions;  // enabled ones only
  std::vector<TrigAction> actions;
  uint32_t flags = 0;
  std::array<uint8_t, 28> players{};  // by player group
};

struct MapLocation {
  int left = 0, top = 0, right = 0, bottom = 0;  // pixels
  uint16_t name = 0;                              // string number
};

namespace CondType {
enum : uint8_t {
  None = 0, Countdown = 1, Command = 2, Bring = 3, Accumulate = 4, Kill = 5, CommandMost = 6, CommandMostAt = 7,
  MostKills = 8, HighestScore = 9, MostResources = 10, Switch = 11, ElapsedTime = 12, Briefing = 13, Opponents = 14,
  Deaths = 15, CommandLeast = 16, CommandLeastAt = 17, LeastKills = 18, LowestScore = 19, LeastResources = 20,
  Score = 21, Always = 22, Never = 23
};
}
namespace ActType {
enum : uint8_t {
  Victory = 1, Defeat = 2, Preserve = 3, Wait = 4, Transmission = 7, PlayWav = 8, DisplayText = 9,
  CenterView = 10, SetObjectives = 12, SetSwitch = 13, SetCountdown = 14, MinimapPing = 28, TalkingPortrait = 29,
  Comment = 47
};
}
namespace PlayerGroup {
enum : uint32_t { CurrentPlayer = 13, Foes = 14, Allies = 15, Neutral = 16, AllPlayers = 17, Force1 = 18 };
}

struct MissionScript {
  std::vector<Trigger> triggers;
  std::vector<MapLocation> locations;  // location n is locations[n - 1]
  std::array<uint8_t, 8> force{};      // players 1 to 8
  std::string str;                     // the raw STR section

  bool empty() const { return triggers.empty(); }
  // A string's raw bytes (colour codes and all), "" for none.
  std::string string(uint32_t number) const;
  // Whether the trigger runs for player 0-11.
  bool runsFor(const Trigger& t, int player) const;
  // Whether a condition's player group includes `player` when run for them.
  bool groupHas(uint32_t group, int player) const;
};

MissionScript parseMissionScript(const std::string& chk);

// For matching what StarCraft shows against the map's strings: lower-case
// letters and digits only, other bytes kept as they are.
std::string matchKey(const std::string& text);

const char* condTypeName(uint8_t type);
const char* actTypeName(uint8_t type);

} // namespace bc
