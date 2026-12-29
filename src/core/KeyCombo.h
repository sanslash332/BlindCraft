// BlindCraft - canonical virtual-key codes, key combos, and key classification.
// SPDX-License-Identifier: MIT
//
// Single source of truth for Windows virtual-key codes, modifier masks,
// key naming/parsing, and reserved/modifier key checks across BlindCraft.
//
// Design rationale:
//   - Portable in src/core/ with zero <windows.h> dependency so all keyboard
//     logic and unit tests build and run on any OS.
//   - Constants live under `bc::vkey` (PascalCase) rather than `VK_*` macros
//     so including both KeyCombo.h and <windows.h> in src/game/ or src/platform/
//     never collides with Win32 preprocessor macros, and never shadows local
//     `vk` variables or the `KeyCombo::vk` field.
//   - Reference: https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
#pragma once

#include <cstdint>
#include <string>

namespace bc {

// Canonical Windows virtual-key codes (winuser.h), exposed portably without
// pulling in <windows.h>.
namespace vkey {

inline constexpr uint16_t Backspace = 0x08;
inline constexpr uint16_t Tab = 0x09;
inline constexpr uint16_t Return = 0x0D;
inline constexpr uint16_t Shift = 0x10;
inline constexpr uint16_t Control = 0x11;
inline constexpr uint16_t Menu = 0x12;     // Alt
inline constexpr uint16_t Pause = 0x13;
inline constexpr uint16_t Capital = 0x14;  // Caps Lock
inline constexpr uint16_t Escape = 0x1B;

inline constexpr uint16_t Space = 0x20;
inline constexpr uint16_t PageUp = 0x21;
inline constexpr uint16_t PageDown = 0x22;
inline constexpr uint16_t End = 0x23;
inline constexpr uint16_t Home = 0x24;
inline constexpr uint16_t Left = 0x25;
inline constexpr uint16_t Up = 0x26;
inline constexpr uint16_t Right = 0x27;
inline constexpr uint16_t Down = 0x28;
inline constexpr uint16_t Snapshot = 0x2C;  // PrintScreen
inline constexpr uint16_t Insert = 0x2D;
inline constexpr uint16_t Delete = 0x2E;

inline constexpr uint16_t LWin = 0x5B;
inline constexpr uint16_t RWin = 0x5C;
inline constexpr uint16_t Apps = 0x5D;

inline constexpr uint16_t Keypad0 = 0x60;
inline constexpr uint16_t Keypad1 = 0x61;
inline constexpr uint16_t Keypad2 = 0x62;
inline constexpr uint16_t Keypad3 = 0x63;
inline constexpr uint16_t Keypad4 = 0x64;
inline constexpr uint16_t Keypad5 = 0x65;
inline constexpr uint16_t Keypad6 = 0x66;
inline constexpr uint16_t Keypad7 = 0x67;
inline constexpr uint16_t Keypad8 = 0x68;
inline constexpr uint16_t Keypad9 = 0x69;
inline constexpr uint16_t KeypadStar = 0x6A;
inline constexpr uint16_t KeypadPlus = 0x6B;
inline constexpr uint16_t KeypadMinus = 0x6D;
inline constexpr uint16_t KeypadDot = 0x6E;
inline constexpr uint16_t KeypadSlash = 0x6F;

inline constexpr uint16_t F1 = 0x70;
inline constexpr uint16_t F2 = 0x71;
inline constexpr uint16_t F3 = 0x72;
inline constexpr uint16_t F4 = 0x73;
inline constexpr uint16_t F5 = 0x74;
inline constexpr uint16_t F6 = 0x75;
inline constexpr uint16_t F7 = 0x76;
inline constexpr uint16_t F8 = 0x77;
inline constexpr uint16_t F9 = 0x78;
inline constexpr uint16_t F10 = 0x79;
inline constexpr uint16_t F11 = 0x7A;
inline constexpr uint16_t F12 = 0x7B;

inline constexpr uint16_t NumLock = 0x90;
inline constexpr uint16_t Scroll = 0x91;

inline constexpr uint16_t LShift = 0xA0;
inline constexpr uint16_t RShift = 0xA1;
inline constexpr uint16_t LControl = 0xA2;
inline constexpr uint16_t RControl = 0xA3;
inline constexpr uint16_t LMenu = 0xA4;
inline constexpr uint16_t RMenu = 0xA5;

inline constexpr uint16_t Semicolon = 0xBA;
inline constexpr uint16_t Equals = 0xBB;
inline constexpr uint16_t Comma = 0xBC;
inline constexpr uint16_t Minus = 0xBD;
inline constexpr uint16_t Period = 0xBE;
inline constexpr uint16_t Slash = 0xBF;
inline constexpr uint16_t Backquote = 0xC0;
inline constexpr uint16_t LeftBracket = 0xDB;
inline constexpr uint16_t Backslash = 0xDC;
inline constexpr uint16_t RightBracket = 0xDD;
inline constexpr uint16_t Apostrophe = 0xDE;

}  // namespace vkey

// One bit per Ctrl/Shift combination for a key already known to include Alt.
constexpr uint8_t altModifierBit(bool ctrl, bool shift) {
  return static_cast<uint8_t>(1u << ((ctrl ? 1u : 0u) | (shift ? 2u : 0u)));
}

// Represents one physical key plus its Ctrl/Shift/Alt modifiers, packed into
// a compact 32-bit code for fast map lookups and serialization.
struct KeyCombo {
  uint16_t vk = 0;  // Windows virtual-key code (see bc::vkey)
  bool ctrl = false, shift = false, alt = false;

  uint32_t code() const { return vk | (ctrl ? 0x10000u : 0) | (shift ? 0x20000u : 0) | (alt ? 0x40000u : 0); }
  static KeyCombo fromCode(uint32_t c) {
    KeyCombo k;
    k.vk = static_cast<uint16_t>(c & 0xFFFF);
    k.ctrl = (c & 0x10000u) != 0;
    k.shift = (c & 0x20000u) != 0;
    k.alt = (c & 0x40000u) != 0;
    return k;
  }
  bool operator==(const KeyCombo& o) const { return code() == o.code(); }
  bool operator<(const KeyCombo& o) const { return code() < o.code(); }

  // "Ctrl+Shift+E", "Page Down", "Semicolon". Empty for an unknown key.
  std::string name() const;
  // The reverse of name(); false for anything it can't read.
  static bool parse(const std::string& text, KeyCombo& out);
};

// The name of a key without modifiers, or "" when BlindCraft has none for it.
std::string keyName(uint16_t vk);

// Returns true for modifier and lock keys that never act as standalone action
// triggers (Shift, Ctrl, Alt, Win, Apps, Caps/Num/Scroll Lock).
bool isModifierKey(uint16_t vk);

// Returns true for virtual keys whose Alt combinations belong permanently to
// Windows (Alt+Tab task switching and Alt+F4 window close) and must never be
// swallowed by KeyboardHook or rebound by the player.
bool isOsAltReserved(uint16_t vk);

// Returns true for keys permanently reserved by Windows or BlindCraft itself
// that must never be rebound or displaced in the Key bindings menu:
//   F10 (game menu), F11 (passthrough toggle), F7 (chat), Escape (cancel),
//   PrintScreen (screenshot), Alt+Tab / Alt+F4 (OS window management),
//   Ctrl+Shift+F1 (switch control scheme), Ctrl+Shift+F2 (bug report).
bool isReservedSystemKey(const KeyCombo& k);

// Returns true for Shift+Enter without Ctrl/Alt, which KeyboardHook reserves
// in Classic controls to open StarCraft's chat line.
bool isClassicChatKey(const KeyCombo& k);

} // namespace bc
