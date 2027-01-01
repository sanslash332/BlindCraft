// SPDX-License-Identifier: MIT
#include "KeyCombo.h"

#include <cctype>
#include <cstring>

namespace bc {

namespace {

struct Named {
  uint16_t vk;
  const char* name;
};

// Human-readable names for non-alphanumeric, non-function keys, referencing
// the canonical bc::vkey constants defined in KeyCombo.h.
const Named kNames[] = {
    {vkey::Backspace, "Backspace"},   {vkey::Tab, "Tab"},
    {vkey::Return, "Enter"},          {vkey::Pause, "Pause"},
    {vkey::Escape, "Escape"},         {vkey::Space, "Space"},
    {vkey::PageUp, "Page Up"},        {vkey::PageDown, "Page Down"},
    {vkey::End, "End"},               {vkey::Home, "Home"},
    {vkey::Left, "Left"},             {vkey::Up, "Up"},
    {vkey::Right, "Right"},           {vkey::Down, "Down"},
    {vkey::Insert, "Insert"},         {vkey::Delete, "Delete"},
    {vkey::Keypad0, "Keypad 0"},      {vkey::Keypad1, "Keypad 1"},
    {vkey::Keypad2, "Keypad 2"},      {vkey::Keypad3, "Keypad 3"},
    {vkey::Keypad4, "Keypad 4"},      {vkey::Keypad5, "Keypad 5"},
    {vkey::Keypad6, "Keypad 6"},      {vkey::Keypad7, "Keypad 7"},
    {vkey::Keypad8, "Keypad 8"},      {vkey::Keypad9, "Keypad 9"},
    {vkey::KeypadStar, "Keypad Star"},   {vkey::KeypadPlus, "Keypad Plus"},
    {vkey::KeypadMinus, "Keypad Minus"}, {vkey::KeypadDot, "Keypad Dot"},
    {vkey::KeypadSlash, "Keypad Slash"},
    {vkey::Semicolon, "Semicolon"},   {vkey::Equals, "Equals"},
    {vkey::Comma, "Comma"},           {vkey::Minus, "Minus"},
    {vkey::Period, "Period"},         {vkey::Slash, "Slash"},
    {vkey::Backquote, "Backquote"},   {vkey::LeftBracket, "Left Bracket"},
    {vkey::Backslash, "Backslash"},   {vkey::RightBracket, "Right Bracket"},
    {vkey::Apostrophe, "Apostrophe"},
};

bool same(const std::string& a, const char* b) {
  if (a.size() != std::strlen(b)) return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
  return true;
}

}  // namespace

std::string keyName(uint16_t vk) {
  if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::string(1, static_cast<char>(vk));
  if (vk >= vkey::F1 && vk <= vkey::F12) return "F" + std::to_string(vk - vkey::F1 + 1);
  for (const auto& n : kNames)
    if (n.vk == vk) return n.name;
  return {};
}

bool isModifierKey(uint16_t vk) {
  switch (vk) {
    case vkey::Shift:
    case vkey::LShift:
    case vkey::RShift:
    case vkey::Control:
    case vkey::LControl:
    case vkey::RControl:
    case vkey::Menu:
    case vkey::LMenu:
    case vkey::RMenu:
    case vkey::LWin:
    case vkey::RWin:
    case vkey::Apps:
    case vkey::Capital:
    case vkey::NumLock:
    case vkey::Scroll:
      return true;
    default:
      return false;
  }
}

bool isOsAltReserved(uint16_t vk) { return vk == vkey::Tab || vk == vkey::F4; }

bool isReservedSystemKey(const KeyCombo& k) {
  if (k.vk == vkey::F10 || k.vk == vkey::F11 || k.vk == vkey::F7 || k.vk == vkey::Escape || k.vk == vkey::Snapshot) {
    return true;
  }
  if (k.alt && isOsAltReserved(k.vk)) return true;
  if (k.ctrl && k.shift && (k.vk == vkey::F1 || k.vk == vkey::F2)) return true;
  return false;
}

bool isClassicChatKey(const KeyCombo& k) { return k.vk == vkey::Return && k.shift && !k.ctrl && !k.alt; }

std::string KeyCombo::name() const {
  const std::string key = keyName(vk);
  if (key.empty()) return {};
  std::string s;
  if (ctrl) s += "Ctrl+";
  if (alt) s += "Alt+";
  if (shift) s += "Shift+";
  return s + key;
}

bool KeyCombo::parse(const std::string& text, KeyCombo& out) {
  KeyCombo k;
  std::string rest = text;
  // Modifiers, in any order, each followed by '+'.
  for (;;) {
    const size_t plus = rest.find('+');
    if (plus == std::string::npos || plus == 0 || plus + 1 >= rest.size()) break;
    const std::string mod = rest.substr(0, plus);
    if (same(mod, "Ctrl") || same(mod, "Control")) k.ctrl = true;
    else if (same(mod, "Shift")) k.shift = true;
    else if (same(mod, "Alt")) k.alt = true;
    else break;
    rest = rest.substr(plus + 1);
  }
  if (rest.size() == 1 && std::isalnum(static_cast<unsigned char>(rest[0]))) {
    k.vk = static_cast<uint16_t>(std::toupper(static_cast<unsigned char>(rest[0])));
    out = k;
    return true;
  }
  if ((rest[0] == 'F' || rest[0] == 'f') && rest.size() <= 3 && rest.size() >= 2) {
    int n = 0;
    for (size_t i = 1; i < rest.size(); ++i) {
      if (!std::isdigit(static_cast<unsigned char>(rest[i]))) return false;
      n = n * 10 + (rest[i] - '0');
    }
    if (n < 1 || n > 12) return false;
    k.vk = static_cast<uint16_t>(vkey::F1 + n - 1);
    out = k;
    return true;
  }
  for (const auto& n : kNames)
    if (same(rest, n.name)) {
      k.vk = n.vk;
      out = k;
      return true;
    }
  return false;
}

} // namespace bc
