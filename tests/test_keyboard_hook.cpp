// SPDX-License-Identifier: MIT
#include <cstdio>

#include "core/KeyCombo.h"
#include "platform/Dialogs.h"
#include "platform/KeyboardHook.h"

namespace bc {
struct KeyboardHookTest {
  static bool key(KeyboardHook& hook, DWORD vk, bool down = true, bool alt = false,
                  bool ctrl = false, bool shift = false, bool focused = true, bool injected = false,
                  uint64_t nowMs = 0) {
    KBDLLHOOKSTRUCT event{};
    event.vkCode = vk;
    if (alt) event.flags |= LLKHF_ALTDOWN;
    if (injected) event.flags |= LLKHF_INJECTED;
    return hook.route(down ? WM_KEYDOWN : WM_KEYUP, event, focused, ctrl, shift,
                      nowMs ? nowMs : GetTickCount64());
  }
  static void setScreenAt(KeyboardHook& hook, StarCraftKeys keys, uint64_t nowMs) {
    hook.starCraftKeysMs_.store(nowMs);
    if (hook.starCraftKeys_.exchange(keys) != keys) {
      hook.invalidateKeyRepeats();
      hook.invalidateLobbyHistory();
    }
  }
  static bool postNativeGameMenu(HWND window) { return KeyboardHook::postNativeGameMenu(window); }
};
}  // namespace bc

int main() {
  using namespace bc;
  KeyboardHook hook;
  hook.setInGame(true);
  std::array<uint8_t, 256> masks{};
  masks['M'] = altModifierBit(false, false) | altModifierBit(true, false);
  hook.setCapturedAltKeys(masks);
  KeyEvent event;
  int failures = 0;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); ++failures; } } while (false)

  // ---- Story 009: Alt repeat continuity and menu/epoch invalidation ----
  CHECK(KeyboardHookTest::key(hook, 'M', true, true));
  CHECK(hook.poll(event) && event.alt && !event.repeat);
  CHECK(KeyboardHookTest::key(hook, 'M', true, true));
  CHECK(hook.poll(event) && event.alt && event.repeat);
  CHECK(KeyboardHookTest::key(hook, 'M', true, true, true));
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, 'M'));
  CHECK(!hook.poll(event));
  CHECK(!KeyboardHookTest::key(hook, 'M', false, false, false, false, true, true));
  CHECK(KeyboardHookTest::key(hook, 'M', false, false, false, false, false));
  CHECK(KeyboardHookTest::key(hook, 'M'));
  CHECK(hook.poll(event) && !event.alt && !event.repeat);
  CHECK(KeyboardHookTest::key(hook, 'M', false));

  CHECK(KeyboardHookTest::key(hook, vkey::Return));
  CHECK(KeyboardHookTest::key(hook, vkey::Return));
  CHECK(hook.poll(event) && !event.repeat);
  hook.invalidateKeyRepeats();  // game thread closes a menu while Enter is held
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, vkey::Return));
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, vkey::Return, false));

  hook.setStarCraftKeys(StarCraftKeys::Buttons);
  CHECK(!KeyboardHookTest::key(hook, 'M', true, true));
  CHECK(!KeyboardHookTest::key(hook, 'M', false));
  CHECK(!hook.poll(event));
  hook.setStarCraftKeys(StarCraftKeys::None);
  hook.setCapturingKey(true);
  CHECK(!KeyboardHookTest::key(hook, vkey::Tab, true, true));
  CHECK(!KeyboardHookTest::key(hook, vkey::Tab, false));
  CHECK(KeyboardHookTest::key(hook, 'K', true, true));
  CHECK(hook.poll(event) && event.alt && event.vk == 'K' && !event.repeat);
  CHECK(KeyboardHookTest::key(hook, 'K', true, true));
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, 'K', false));

  // ---- Story 010: Key bindings capture rejects F11 & Ctrl+Shift+F2 without side effects ----
  CHECK(!hook.passthrough());
  CHECK(KeyboardHookTest::key(hook, vkey::F11));
  CHECK(!hook.passthrough());  // must NOT toggle passthrough while capturing
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F11 && !event.repeat);
  CHECK(KeyboardHookTest::key(hook, vkey::F11));  // repeat suppressed during capture
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, vkey::F11, false));

  CHECK(KeyboardHookTest::key(hook, vkey::F2, true, false, true, true));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F2 && event.ctrl && event.shift &&
        !event.repeat);
  CHECK(KeyboardHookTest::key(hook, vkey::F2, true, false, true, true));  // repeat suppressed
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, vkey::F2, false, false, true, true));

  CHECK(KeyboardHookTest::key(hook, vkey::F10));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F10);
  CHECK(KeyboardHookTest::key(hook, vkey::F10, false));
  CHECK(KeyboardHookTest::key(hook, vkey::Escape));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::Escape);
  CHECK(KeyboardHookTest::key(hook, vkey::Escape, false));
  hook.setCapturingKey(false);

  // ---- Story 010: Native dialog during a match (F11 passthrough + Ctrl+Shift+F2 vs F2) ----
  const uint64_t tDialog = 50000;
  KeyboardHookTest::setScreenAt(hook, StarCraftKeys::Buttons, tDialog);
  // Ctrl+Shift+F2 dispatches once (non-repeatable) for bug report, not plain F2.
  CHECK(KeyboardHookTest::key(hook, vkey::F2, true, false, true, true, true, false, tDialog + 10));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F2 && event.ctrl && event.shift &&
        !event.repeat);
  CHECK(KeyboardHookTest::key(hook, vkey::F2, true, false, true, true, true, false, tDialog + 20));
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, vkey::F2, false, false, true, true, true, false, tDialog + 30));

  // Plain F2 still dispatches to MenuReader.
  CHECK(KeyboardHookTest::key(hook, vkey::F2, true, false, false, false, true, false, tDialog + 40));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F2 && !event.ctrl && !event.shift);
  CHECK(KeyboardHookTest::key(hook, vkey::F2, false, false, false, false, true, false, tDialog + 50));

  // F11 toggles passthrough ON during a native dialog; dialog keys then pass straight to StarCraft.
  CHECK(KeyboardHookTest::key(hook, vkey::F11, true, false, false, false, true, false, tDialog + 60));
  CHECK(hook.passthrough());
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::PassthroughOn);
  CHECK(KeyboardHookTest::key(hook, vkey::F11, false, false, false, false, true, false, tDialog + 70));
  CHECK(!KeyboardHookTest::key(hook, vkey::Down, true, false, false, false, true, false, tDialog + 80));
  CHECK(!KeyboardHookTest::key(hook, vkey::Down, false, false, false, false, true, false, tDialog + 90));
  CHECK(!KeyboardHookTest::key(hook, vkey::F2, true, false, false, false, true, false, tDialog + 100));
  CHECK(!KeyboardHookTest::key(hook, vkey::F2, false, false, false, false, true, false, tDialog + 110));
  CHECK(!hook.poll(event));

  // F11 toggles passthrough OFF again during the same native dialog; MenuReader regains keys.
  CHECK(KeyboardHookTest::key(hook, vkey::F11, true, false, false, false, true, false, tDialog + 120));
  CHECK(!hook.passthrough());
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::PassthroughOff);
  CHECK(KeyboardHookTest::key(hook, vkey::F11, false, false, false, false, true, false, tDialog + 130));
  CHECK(KeyboardHookTest::key(hook, vkey::Down, true, false, false, false, true, false, tDialog + 140));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::Down);
  CHECK(KeyboardHookTest::key(hook, vkey::Down, false, false, false, false, true, false, tDialog + 150));
  KeyboardHookTest::setScreenAt(hook, StarCraftKeys::None, tDialog + 160);

  // ---- Story 010: Sound RTS F7 pending chat -> confirm -> open -> close ----
  const uint64_t tChat = 100000;
  hook.setRtsControls(true);
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Pending);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending && event.vk == vkey::F7 &&
        event.token != 0 && event.token == hook.chatPendingToken());
  const uint32_t chatToken = event.token;
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 10));

  // Typing while Pending is discarded (consumed, neither passed to StarCraft nor queued for BlindCraft).
  CHECK(KeyboardHookTest::key(hook, 'A', true, false, false, false, true, false, tChat + 20));
  CHECK(!hook.poll(event));
  // Alt+Tab and Alt+F4 are never blocked while Pending.
  CHECK(!KeyboardHookTest::key(hook, vkey::Tab, true, true, false, false, true, false, tChat + 25));
  CHECK(!KeyboardHookTest::key(hook, vkey::Tab, false, true, false, false, true, false, tChat + 26));
  CHECK(!KeyboardHookTest::key(hook, vkey::F4, true, true, false, false, true, false, tChat + 27));
  CHECK(!KeyboardHookTest::key(hook, vkey::F4, false, true, false, false, true, false, tChat + 28));

  // Confirmation transitions Pending -> Open only for the matching token; held 'A' repeat & key-up keep consumed!
  CHECK(!hook.confirmChatOpen(chatToken - 1));
  CHECK(hook.confirmChatOpen(chatToken));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Open);
  CHECK(KeyboardHookTest::key(hook, 'A', true, false, false, false, true, false, tChat + 30));  // repeat suppressed
  CHECK(!hook.poll(event));
  CHECK(KeyboardHookTest::key(hook, 'A', false, false, false, false, true, false, tChat + 40));  // key-up swallowed

  // Fresh typing while Open passes straight through to StarCraft; Enter closes chat with ChatEnded.
  CHECK(!KeyboardHookTest::key(hook, 'H', true, false, false, false, true, false, tChat + 50));
  CHECK(!KeyboardHookTest::key(hook, 'H', false, false, false, false, true, false, tChat + 60));
  CHECK(!hook.poll(event));
  CHECK(!KeyboardHookTest::key(hook, vkey::Return, true, false, false, false, true, false, tChat + 70));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatEnded);
  CHECK(!KeyboardHookTest::key(hook, vkey::Return, false, false, false, false, true, false, tChat + 80));

  // ---- Story 010: Pending cancellation via Escape, focus loss, timeout, and match end ----
  // 1) Escape cancels Pending and keeps held typing key consumed until release.
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 200));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending);
  const uint32_t escToken = event.token;
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 205));
  CHECK(KeyboardHookTest::key(hook, 'G', true, false, false, false, true, false, tChat + 210));
  CHECK(KeyboardHookTest::key(hook, vkey::Escape, true, false, false, false, true, false, tChat + 220));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(!hook.confirmChatOpen(escToken));  // cannot confirm after Escape cancelled it
  CHECK(KeyboardHookTest::key(hook, vkey::Escape, false, false, false, false, true, false, tChat + 225));
  CHECK(KeyboardHookTest::key(hook, 'G', true, false, false, false, true, false, tChat + 230));  // still suppressed
  CHECK(KeyboardHookTest::key(hook, 'G', false, false, false, false, true, false, tChat + 235));  // still swallowed
  CHECK(!hook.poll(event));

  // 1b) Rapid F7 -> Escape -> F7 before polling: stale ChatPending has an older token than chatPendingToken().
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 250));
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 252));
  CHECK(KeyboardHookTest::key(hook, vkey::Escape, true, false, false, false, true, false, tChat + 254));
  CHECK(KeyboardHookTest::key(hook, vkey::Escape, false, false, false, false, true, false, tChat + 256));
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 258));
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 260));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Pending);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending && event.token != hook.chatPendingToken());
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending && event.token == hook.chatPendingToken());
  CHECK(hook.cancelChatPending(event.token));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);

  // 1c) Ctrl+F7 / Shift+F7 do not open Sound RTS chat, and switching to Classic cancels Pending.
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, true, false, true, false, tChat + 280));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::F7 && event.ctrl);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, true, false, true, false, tChat + 282));
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 290));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Pending);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 292));
  hook.setRtsControls(false);
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  hook.setRtsControls(true);

  // 2) Focus loss cancels Pending and passes key untouched to other app.
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 400));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 405));
  CHECK(!KeyboardHookTest::key(hook, 'X', true, false, false, false, false, false, tChat + 450));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(!KeyboardHookTest::key(hook, 'X', false, false, false, false, false, false, tChat + 460));

  // 3) Timeout cancels Pending so keyboard is never trapped.
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 1000));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 1010));
  CHECK(KeyboardHookTest::key(hook, 'Q', true, false, false, false, true, false,
                              tChat + 1000 + KeyboardHook::kChatPendingTimeoutMs));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == 'Q');
  CHECK(KeyboardHookTest::key(hook, 'Q', false, false, false, false, true, false,
                              tChat + 1000 + KeyboardHook::kChatPendingTimeoutMs + 10));

  // 4) Match end cancels Pending.
  CHECK(KeyboardHookTest::key(hook, vkey::F7, true, false, false, false, true, false, tChat + 3000));
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatPending);
  CHECK(KeyboardHookTest::key(hook, vkey::F7, false, false, false, false, true, false, tChat + 3010));
  hook.setInGame(false);
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  hook.setInGame(true);

  // 5) Classic Shift+Enter remains unchanged (immediate Open + ChatStarted + passes to StarCraft).
  hook.setRtsControls(false);
  CHECK(!KeyboardHookTest::key(hook, vkey::Return, true, false, false, true, true, false, tChat + 4000));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Open);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatStarted);
  CHECK(!KeyboardHookTest::key(hook, vkey::Return, false, false, false, true, true, false, tChat + 4010));
  CHECK(!KeyboardHookTest::key(hook, vkey::Escape, true, false, false, false, true, false, tChat + 4020));
  CHECK(hook.chatState() == KeyboardHook::ChatState::Closed);
  CHECK(hook.poll(event) && event.kind == KeyEvent::Kind::ChatEnded);
  CHECK(!KeyboardHookTest::key(hook, vkey::Escape, false, false, false, false, true, false, tChat + 4030));

    // The menu command posts exactly one normal F10 pair to its target. A
    // message-only window makes the test independent of desktop focus.
    const HWND receiver = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    CHECK(receiver != nullptr);
    if (receiver) {
      KeyboardHook menu;
      menu.setInGame(true);
      menu.setGameWindow(receiver);
      CHECK(!menu.openNativeGameMenu());  // a background target must not receive the key
      MSG msg{};
      CHECK(!PeekMessageW(&msg, receiver, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE));
      CHECK(KeyboardHookTest::postNativeGameMenu(receiver));
      const UINT scan = MapVirtualKeyW(vkey::F10, MAPVK_VK_TO_VSC);
      CHECK(PeekMessageW(&msg, receiver, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE) &&
        msg.message == WM_KEYDOWN && msg.wParam == vkey::F10 && msg.lParam == MAKELPARAM(1, scan));
      CHECK(PeekMessageW(&msg, receiver, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE) &&
        msg.message == WM_KEYUP && msg.wParam == vkey::F10 && msg.lParam == MAKELPARAM(1, scan | 0xC000));
      CHECK(!PeekMessageW(&msg, receiver, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE));
      CHECK(!menu.poll(event));
      DestroyWindow(receiver);
    }

    // The edit-specific activation bit is distinct from a combo or dialog
    // flag; route editing only while the currently observed field has it.
    DialogControl edit;
    edit.type = DialogControl::Type::Edit;
    edit.flags = 0x8;
    CHECK(!edit.editActive());
    edit.flags |= 0x40000000;
    CHECK(edit.editActive());
    DialogControl other = edit;
    other.type = DialogControl::Type::Combo;
    CHECK(!other.editActive());

    // Native dialog routing must stay identical on either side of match start.
  for (const bool inGame : {false, true}) {
    KeyboardHook menu;
    menu.setInGame(inGame);
    const uint64_t t = 200000;
    const auto tap = [&](uint16_t vk, bool consumed, bool queued, bool alt = false, bool ctrl = false,
                         bool shift = false, uint64_t offset = 10, bool focused = true) {
      CHECK(KeyboardHookTest::key(menu, vk, true, alt, ctrl, shift, focused, false, t + offset) == consumed);
      CHECK(KeyboardHookTest::key(menu, vk, false, alt, ctrl, shift, focused, false, t + offset) == consumed);
      if (queued) CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vk &&
                        event.alt == alt && event.ctrl == ctrl && event.shift == shift && !event.repeat);
      CHECK(!menu.poll(event));
    };

    for (const auto mode : {StarCraftKeys::Buttons, StarCraftKeys::Typing, StarCraftKeys::Combo,
                            StarCraftKeys::ComboOpen}) {
      KeyboardHookTest::setScreenAt(menu, mode, t);
      const bool combo = mode == StarCraftKeys::Combo || mode == StarCraftKeys::ComboOpen;
      const bool popup = mode == StarCraftKeys::ComboOpen;
      const bool navigation = combo || mode == StarCraftKeys::Buttons;
      for (const auto vk : {vkey::Up, vkey::Down, vkey::Home, vkey::End, vkey::Return, vkey::Space})
        tap(vk, navigation, navigation);
      for (const auto vk : {vkey::Left, vkey::Right}) tap(vk, combo, combo);
      for (const auto vk : {vkey::Tab, vkey::F1, vkey::F2}) tap(vk, true, true);
      tap(vkey::Tab, true, true, false, false, true);
      tap(vkey::Tab, false, false, false, true, true);
      tap(vkey::F1, false, false, false, false, true);
      tap(vkey::F2, inGame, inGame, false, true, true);
      tap(vkey::Left, false, false, false, true);
      tap(vkey::Return, false, false, false, false, true);
      tap(vkey::Escape, popup, popup);
      tap(vkey::Escape, false, false, false, true);
      tap(vkey::Escape, false, false, false, false, true);
      tap(vkey::Escape, false, false, true);
      tap(vkey::Tab, false, false, true);
      tap(vkey::F4, false, false, true);
      tap(vkey::F9, !inGame, !inGame);
      tap(vkey::Down, false, false, false, false, false, 10, false);
    }

    // Cancellation must not repeat or leak an Escape to the parent after
    // changing from ComboOpen to Combo while the key is still held.
    CHECK(KeyboardHookTest::key(menu, vkey::Escape, true, false, false, false, true, false, t + 10));
    CHECK(menu.poll(event) && event.vk == vkey::Escape && !event.repeat);
    CHECK(KeyboardHookTest::key(menu, vkey::Escape, true, false, false, false, true, false, t + 20));
    CHECK(!menu.poll(event));
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::Combo, t);
    CHECK(KeyboardHookTest::key(menu, vkey::Escape, true, false, false, false, true, false, t + 30));
    CHECK(KeyboardHookTest::key(menu, vkey::Escape, false, false, false, false, true, false, t + 40));
    CHECK(!menu.poll(event));
    tap(vkey::Escape, false, false);

    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::ComboClosing, t);
    tap(vkey::Escape, true, false);
    tap(vkey::Escape, false, false, false, true);
    tap(vkey::Tab, true, true);
    tap(vkey::Tab, true, true, false, false, true);

    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::FocusPending, t);
    for (const auto vk : {vkey::Up, vkey::Left, vkey::Return, vkey::Space, vkey::Backspace}) tap(vk, true, false);
    tap('A', true, false, false, false, true);
    tap(vkey::Tab, true, true, false, false, true);
    tap(vkey::F1, true, true);
    tap(vkey::F2, inGame, inGame, false, true, true);
    tap(vkey::Escape, false, false);
    tap(vkey::F9, !inGame, !inGame);
    tap(vkey::F10, false, false);
    tap(vkey::F4, false, false, true);

    KeyboardHookTest::setScreenAt(menu, edit.editActive() ? StarCraftKeys::Typing : StarCraftKeys::FocusPending, t);
    tap('A', false, false);
    tap(vkey::Backspace, false, false);
    tap(vkey::Return, false, false);
    tap(vkey::Tab, true, true, false, false, true);

    // Tab away from an edit without confirmed focus into a native list:
    // list navigation must be delivered to StarCraft, not queued or blocked.
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::Typing, t);
    for (const auto vk : {vkey::Up, vkey::Down, vkey::Home, vkey::End, vkey::PageUp, vkey::PageDown})
      tap(vk, false, false);
    tap(vkey::Tab, true, true);
    tap(vkey::Tab, true, true, false, false, true);

    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::ComboOpen, t);
    tap(vkey::Down, true, true, false, false, false, 699);
    // Once expired, menu bindings yield to StarCraft outside a match and
    // the ordinary BlindCraft gameplay routing resumes during a match.
    tap('P', false, false, false, false, false, 699);
    tap('P', inGame, inGame, false, false, false, 700);
    tap(vkey::Escape, inGame, inGame, false, false, false, 700);

    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::ComboOpen, t);
    if (inGame) {
      for (const auto kind : {KeyEvent::Kind::PassthroughOn, KeyEvent::Kind::PassthroughOff}) {
        CHECK(KeyboardHookTest::key(menu, vkey::F11, true, false, false, false, true, false, t + 10));
        CHECK(menu.poll(event) && event.kind == kind);
        CHECK(KeyboardHookTest::key(menu, vkey::F11, false, false, false, false, true, false, t + 20));
        const bool captured = kind == KeyEvent::Kind::PassthroughOff;
        tap(vkey::Left, captured, captured);
        tap(vkey::Escape, captured, captured);
      }
      CHECK(KeyboardHookTest::key(menu, vkey::F11, true, false, false, false, true, false, t + 30));
      CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::PassthroughOn);
      CHECK(KeyboardHookTest::key(menu, vkey::F11, false, false, false, false, true, false, t + 31));
      menu.setInGame(false);
      CHECK(!menu.passthrough());
      KeyboardHookTest::setScreenAt(menu, StarCraftKeys::Buttons, t);
      tap(vkey::Tab, true, true);
      tap(vkey::Down, true, true);
      tap(vkey::F11, false, false);
    } else {
      tap(vkey::F11, false, false);
    }
    CHECK(!menu.passthrough());
  }

  // Interleave routing with the game thread on both sides of the release.
  // In particular, publish a key after poll() has reported an empty queue.
  for (const auto vk : {vkey::Escape, vkey::Tab}) {
    KeyboardHook menu;
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::ComboOpen, GetTickCount64());
    CHECK(!menu.poll(event));
    std::atomic<bool> consumed{false};
    std::thread keyboard([&] { consumed = KeyboardHookTest::key(menu, vk); });
    keyboard.join();
    CHECK(consumed);
    int posts = 0;
    const auto post = [&] { ++posts; return true; };
    CHECK(!menu.commitComboRelease(post) && posts == 0);
    CHECK(menu.poll(event) && event.vk == vk);
    CHECK(KeyboardHookTest::key(menu, vk, false));
    CHECK(!menu.commitComboRelease([] { return false; }));
    CHECK(menu.commitComboRelease(post) && posts == 1);
    std::thread afterRelease([&] { consumed = KeyboardHookTest::key(menu, vk); });
    afterRelease.join();
    CHECK(consumed);
    if (vk == vkey::Tab) CHECK(menu.poll(event) && event.vk == vkey::Tab);
    CHECK(!menu.poll(event));
    CHECK(KeyboardHookTest::key(menu, vk, false));
  }

  // Start F11 and match exit together. Whichever operation wins, menu
  // passthrough must be off and the next match must start with it off too.
  for (int i = 0; i < 32; ++i) {
    KeyboardHook menu;
    menu.setInGame(true);
    std::promise<void> start;
    auto ready = start.get_future();
    std::thread keyboard([&] {
      ready.wait();
      KeyboardHookTest::key(menu, vkey::F11);
      KeyboardHookTest::key(menu, vkey::F11, false);
    });
    start.set_value();
    menu.setInGame(false);
    keyboard.join();
    CHECK(!menu.passthrough());
    while (menu.poll(event)) {}
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::Buttons, GetTickCount64());
    CHECK(KeyboardHookTest::key(menu, vkey::Tab));
    CHECK(menu.poll(event) && event.vk == vkey::Tab);
    menu.setInGame(true);
    CHECK(!menu.passthrough());
  }

  // A lobby history gesture never turns into a regular gameplay or menu key.
  {
    KeyboardHook menu;
    constexpr uint64_t t = 1000;
    const auto tap = [&](uint16_t vk, bool consumed, bool shift = false, bool ctrl = false, bool focus = true) {
      CHECK(KeyboardHookTest::key(menu, vk, true, false, ctrl, shift, focus, false, t + 10) == consumed);
      CHECK(KeyboardHookTest::key(menu, vk, false, false, ctrl, shift, focus, false, t + 11) == consumed);
    };
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::LobbyHistory, t);
    for (const auto vk : {vkey::Up, vkey::Down}) {
      tap(vk, true);
      CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::LobbyHistory && event.vk == vk);
    }
    tap(vkey::PageUp, false);
    tap(vkey::Up, false, true);
    tap(vkey::Up, false, false, true);
    tap(vkey::Up, false, false, false, false);
    CHECK(!menu.poll(event));
    tap(vkey::Tab, true);
    tap(vkey::Return, false);
    tap(vkey::Space, false);
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::Key && event.vk == vkey::Tab);
    CHECK(!menu.poll(event));
    tap(vkey::Up, true);
    KeyboardHookTest::setScreenAt(menu, StarCraftKeys::LobbyEdit, t);
    CHECK(!menu.poll(event));
    for (const auto vk : {vkey::PageUp, vkey::PageDown}) {
      tap(vk, true);
      CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::LobbyHistory && event.vk == vk);
    }
    for (const auto vk : {vkey::Left, vkey::Up, vkey::Return, vkey::Backspace, vkey::Space}) tap(vk, false);
    tap('A', false);
    tap(vkey::PageUp, true);
    tap(vkey::Shift, false);
    tap(vkey::Tab, true, true);
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::LobbyHistory && event.vk == vkey::PageUp);
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::Key && event.shift);
    CHECK(KeyboardHookTest::key(menu, vkey::PageDown, true, false, false, false, true, false, t + 10));
    CHECK(KeyboardHookTest::key(menu, vkey::PageDown, true, false, false, false, true, false, t + 11));
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::LobbyHistory && !event.repeat);
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::LobbyHistory && event.repeat);
    CHECK(KeyboardHookTest::key(menu, vkey::PageDown, false));
    tap(vkey::PageUp, true);
    menu.setInGame(true);
    CHECK(!menu.poll(event));
    tap(vkey::PageUp, true);
    CHECK(menu.poll(event) && event.kind == KeyEvent::Kind::Key);
  }

  return failures != 0;
}
