// SPDX-License-Identifier: MIT
#include "KeyboardHook.h"

#include "../core/KeyCombo.h"

namespace bc {

KeyboardHook* KeyboardHook::instance_ = nullptr;

namespace {
constexpr size_t kMaxQueued = 256;

bool down(uint16_t vk) { return (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0; }

// Without frames for this long, StarCraft isn't showing the screen any more.
constexpr uint64_t kScreenGoneMs = 700;

// Keys owned by BlindCraft's native-dialog reader (MenuReader). Modifier
// combinations like Ctrl+Shift+F2 are excluded so global bug reports are never
// misrouted as plain F2 screen re-reads.
bool screenKey(uint16_t vk, bool ctrl, bool shift, StarCraftKeys keys) {
  switch (vk) {
    case vkey::Tab:
      return !ctrl && keys != StarCraftKeys::None;
    case vkey::F1: case vkey::F2:
      return !ctrl && !shift && keys != StarCraftKeys::None;
    case vkey::Up: case vkey::Down: case vkey::Home: case vkey::End: case vkey::Return: case vkey::Space:
      return !ctrl && !shift && keys == StarCraftKeys::Buttons;
    default:
      return false;
  }
}
}  // namespace

bool KeyboardHook::start() {
  if (started_.load()) return true;
  if (thread_.joinable()) stop();
  instance_ = this;
  presses_ = {};
  modifiers_ = {};
  std::promise<bool> ready;
  auto installed = ready.get_future();
  thread_ = std::thread([this, ready = std::move(ready)]() mutable { threadMain(ready); });
  if (installed.get()) return true;
  stop();
  return false;
}

void KeyboardHook::stop() {
  if (!thread_.joinable()) return;
  DWORD id = threadId_.load();
  if (id) PostThreadMessageW(id, WM_QUIT, 0, 0);
  thread_.join();
  instance_ = nullptr;
}

void KeyboardHook::threadMain(std::promise<bool>& ready) {
  MSG msg;
  PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // create the queue
  HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, &KeyboardHook::hookProc,
                                 GetModuleHandleW(nullptr), 0);
  if (!hook) {
    ready.set_value(false);
    return;
  }
  threadId_.store(GetCurrentThreadId());
  started_.store(true);
  ready.set_value(true);
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  UnhookWindowsHookEx(hook);
  threadId_.store(0);
  started_.store(false);
}

LRESULT CALLBACK KeyboardHook::hookProc(int code, WPARAM wParam, LPARAM lParam) {
  if (code == HC_ACTION && instance_) {
    const auto* k = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
    if (instance_->handle(wParam, *k)) return 1;  // consumed
  }
  return CallNextHookEx(nullptr, code, wParam, lParam);
}

void KeyboardHook::push(const KeyEvent& e) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (queue_.size() >= kMaxQueued) queue_.pop_front();
  queue_.push_back(e);
}

bool KeyboardHook::typeKey(uint16_t vk) {
  INPUT in[2] = {};
  in[0].type = in[1].type = INPUT_KEYBOARD;
  in[0].ki.wVk = in[1].ki.wVk = vk;
  in[1].ki.dwFlags = KEYEVENTF_KEYUP;
  return SendInput(2, in, sizeof(INPUT)) == 2;
}

bool KeyboardHook::typeKeyIfFocused(uint16_t vk) const {
  if (!isGameFocused()) return false;
  return typeKey(vk);
}

void KeyboardHook::setCapturedAltKeys(const std::array<uint8_t, 256>& masks) {
  for (size_t vk = 0; vk < masks.size(); ++vk) {
    // Never swallow Windows task switching or window close shortcuts.
    const uint8_t mask = isOsAltReserved(static_cast<uint16_t>(vk)) ? 0 : masks[vk];
    capturedAltKeys_[vk].store(mask, std::memory_order_relaxed);
  }
}

bool KeyboardHook::poll(KeyEvent& out) {
  std::lock_guard<std::mutex> lock(mutex_);
  while (!queue_.empty()) {
    out = queue_.front();
    queue_.pop_front();
    if (!out.repeat || out.repeatEpoch == repeatEpoch_.load()) return true;
  }
  return false;
}

bool KeyboardHook::handle(WPARAM msg, const KBDLLHOOKSTRUCT& k) {
  const HWND game = gameWindow_.load();
  return route(msg, k, game && GetForegroundWindow() == game,
               down(vkey::Control), down(vkey::Shift), GetTickCount64());
}

bool KeyboardHook::route(WPARAM msg, const KBDLLHOOKSTRUCT& k, bool focused,
                         bool ctrl, bool shift, uint64_t nowMs) {
  // Do not let an injected up reset a real key held at the same time.
  if ((k.flags & LLKHF_INJECTED) || k.vkCode > 255) return false;
  const auto vk = static_cast<uint8_t>(k.vkCode);
  const bool isDown = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
  const bool isUp = (msg == WM_KEYUP || msg == WM_SYSKEYUP);
  if (isModifierKey(vk)) {
    if ((isDown || isUp) && modifiers_[vk] != isDown) {
      modifiers_[vk] = isDown;
      invalidateKeyRepeats();
    }
    return false;
  }
  if (isUp) return presses_.release(vk);
  if (!isDown) return false;
  const bool alt = (k.flags & LLKHF_ALTDOWN) != 0;
  const auto combo = KeyCombo{vk, ctrl, shift, alt}.code();
  const bool inGame = inGame_.load(), setup = captureAll_.load();
  ChatState chat = chat_.load();
  // Cancel an unconfirmed Sound RTS F7 chat-open attempt immediately on focus
  // loss, match exit, or timeout so the keyboard can never remain trapped and
  // keys of other applications are never intercepted.
  const uint64_t pendingSince = chatPendingSinceMs_.load();
  if (chat == ChatState::Pending &&
      (!focused || !inGame || (nowMs >= pendingSince && nowMs - pendingSince >= kChatPendingTimeoutMs))) {
    cancelChatPending();
    chat = chat_.load();
  }
  const auto epoch = repeatEpoch_.load();
  const uint64_t screenMs = starCraftKeysMs_.load();
  const bool freshScreen = screenMs != 0 && (nowMs <= screenMs || nowMs - screenMs < kScreenGoneMs);
  const auto screen = chat == ChatState::Closed && freshScreen ? starCraftKeys_.load() : StarCraftKeys::None;
  const uint64_t context = (static_cast<uint64_t>(epoch) << 10) |
                           (static_cast<uint64_t>(static_cast<uint8_t>(screen)) << 2) |
                           static_cast<uint8_t>(chat);
  const KeyEvent event{KeyEvent::Kind::Key, vk, ctrl, shift, alt, false, epoch};
  switch (presses_.repeat(vk, combo, context, focused)) {
    case KeyPresses::Repeat::Pass: return false;
    case KeyPresses::Repeat::Suppress: return true;
    case KeyPresses::Repeat::Dispatch: {
      auto repeat = event;
      repeat.repeat = true;
      push(repeat);
      return true;
    }
    case KeyPresses::Repeat::Fresh: break;
  }
  const auto remember = [&](bool consumed, bool repeatable = false) {
    presses_.begin(vk, consumed, repeatable, combo, context);
    return consumed;
  };
  const auto dispatch = [&](bool repeatable = true) {
    push(event);
    return remember(true, repeatable);
  };
  if (!focused || (alt && isOsAltReserved(vk))) return remember(false);
  if (setup) return alt ? remember(false) : dispatch();

  if (!inGame) {
    if (screen != StarCraftKeys::None) {
      if (alt) return remember(false);
      if (screenKey(vk, ctrl, shift, screen)) return dispatch();
    }
    return !alt && vk == vkey::F9 ? dispatch(false) : remember(false);
  }

  // While F7 chat opening is pending confirmation from StarCraft, Escape
  // cancels it cleanly and all other keys (except Alt+Tab/Alt+F4 above) are
  // discarded without reaching StarCraft or BlindCraft, keeping their
  // consumed recipient locked until key-up.
  if (chat == ChatState::Pending) {
    if (!alt && vk == vkey::Escape) cancelChatPending();
    return remember(true, false);
  }

  if (chat == ChatState::Open) {
    if (!alt && (vk == vkey::Return || vk == vkey::Escape)) {
      chat_.store(ChatState::Closed);
      invalidateKeyRepeats();
      push(KeyEvent{KeyEvent::Kind::ChatEnded});
    }
    return remember(false);
  }

  const bool capturing = capturingKey_.load(std::memory_order_relaxed);

  // F11 toggles passthrough in both directions during a match (including while
  // reading a native StarCraft dialog), EXCEPT during Key bindings capture
  // where F11 must reach captureKey() to be rejected as a reserved key.
  if (!capturing && !alt && vk == vkey::F11) {
    const bool now = !passthrough_.load();
    setPassthrough(now);
    push(KeyEvent{now ? KeyEvent::Kind::PassthroughOn : KeyEvent::Kind::PassthroughOff});
    return remember(true, false);
  }
  // When passthrough is active, even native StarCraft dialog keys go straight
  // to StarCraft without MenuReader intercepting them.
  if (passthrough_.load()) return remember(false);

  // Native screens read during a match: Alt keys and non-reader keys go to
  // StarCraft, plain F2 re-reads the screen, and Ctrl+Shift+F2 dispatches once
  // to Session for a bug report without triggering a screen re-read.
  if (!capturing && screen != StarCraftKeys::None) {
    if (alt) return remember(false);
    if (ctrl && shift && vk == vkey::F2) return dispatch(false);
    if (screenKey(vk, ctrl, shift, screen)) return dispatch();
    return remember(false);
  }

  // Alt shortcuts stay StarCraft's and Windows's (Alt+Tab, Alt+F4, Alt+X...)
  // unless explicitly registered for the active control scheme via
  // setCapturedAltKeys(). While the Key bindings editor is capturing a new
  // shortcut, every Alt combination except Alt+Tab and Alt+F4 is captured so
  // players in either control scheme can bind new Alt shortcuts safely.
  if (alt) {
    const bool captured = capturing || (capturedAltKeys_[vk].load(std::memory_order_relaxed) &
                                        altModifierBit(ctrl, shift)) != 0;
    return captured ? dispatch(!capturing) : remember(false);
  }
  if (vk == vkey::Snapshot) return remember(false);

  const bool rts = rts_.load();
  if (rts && !capturing && !ctrl && !shift && vk == vkey::F7) {
    const uint32_t token = chatPendingToken_.fetch_add(1) + 1;
    chatPendingSinceMs_.store(nowMs);
    chat_.store(ChatState::Pending);
    invalidateKeyRepeats();
    // Main loop checks focus, sends Enter, and waits for StarCraft 0x0068C144
    // to confirm chat opened before transitioning to ChatState::Open.
    KeyEvent pending{KeyEvent::Kind::ChatPending, vkey::F7};
    pending.token = token;
    push(pending);
    return remember(true, false);
  }
  if (!rts && !capturing && isClassicChatKey(KeyCombo{vk, ctrl, shift, false})) {
    chat_.store(ChatState::Open);
    invalidateKeyRepeats();
    push(KeyEvent{KeyEvent::Kind::ChatStarted});
    return remember(false);
  }
  const bool bugReport = ctrl && shift && vk == vkey::F2;
  return dispatch(!capturing && !bugReport);
}

} // namespace bc
