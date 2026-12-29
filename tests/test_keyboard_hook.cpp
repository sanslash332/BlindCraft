// SPDX-License-Identifier: MIT
#include <cstdio>

#include "core/KeyCombo.h"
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
    if (hook.starCraftKeys_.exchange(keys) != keys) hook.invalidateKeyRepeats();
  }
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

  return failures != 0;
}
