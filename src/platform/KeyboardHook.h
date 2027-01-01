// BlindCraft - keyboard input that StarCraft does not also receive.
// SPDX-License-Identifier: MIT
//
// The old mod read keys StarCraft also saw, so pressing A for "attack" also
// triggered StarCraft's own A hotkey. BlindCraft installs a low-level
// keyboard hook and *consumes* key presses while a game is running and the
// StarCraft window is in front. Exceptions that always reach the game:
//   - modifier keys on their own, the Windows key, OS Alt shortcuts
//     (Alt+Tab, Alt+F4, Alt+Enter)
//   - everything while "keyboard to StarCraft" is on (F11 toggles it)
//   - chat: Shift+Enter opens StarCraft's chat line and every key goes to
//     StarCraft until the message is sent (Enter) or cancelled (Esc).
// Outside a match (StarCraft's menus) only F9 is taken, to open BlindCraft's
// game setup (while that setup is open it takes every key), and the few keys
// that move around a screen BlindCraft is reading: see StarCraftKeys.
//
// Privacy: the hook looks at a key only when the StarCraft window is the
// foreground window; otherwise it hands the key on untouched. Keys are never
// logged or stored beyond a short in-memory queue for the game loop.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <thread>

#include "../core/KeyPress.h"
#include "Win.h"

namespace bc {

struct KeyEvent {
  enum class Kind : uint8_t { Key, LobbyHistory, PassthroughOn, PassthroughOff, ChatPending, ChatStarted, ChatEnded };
  Kind kind = Kind::Key;
  uint16_t vk = 0;
  bool ctrl = false, shift = false, alt = false;
  bool repeat = false;  // auto-repeat of a held key
  uint32_t repeatEpoch = 0;
  uint32_t token = 0;   // ChatPending attempt or LobbyHistory focus generation
};

// Which keys BlindCraft takes while it reads one of StarCraft's own screens
// (game/MenuReader.h). The rest goes to StarCraft, so its hotkeys work.
enum class StarCraftKeys : uint8_t {
  None,          // no screen is being read
  Buttons,       // Up/Down, Tab, Home/End, Enter/Space, F1/F2
  Typing,        // only Tab, F1/F2: StarCraft handles list navigation or text editing
  Combo,         // Buttons plus Left/Right; do not deliver activation to the native dialog
  ComboOpen,     // Combo plus unmodified Escape to cancel the popup only
  ComboClosing,  // release posted: absorb Escape until the native popup closes
  FocusPending,  // Tab and help still work; block edits until native focus is confirmed
  LobbyHistory,  // History list: Up/Down; do not consume native edit keys
  LobbyEdit      // Confirmed chat edit: PgUp/PgDn, otherwise normal typing
};

class KeyboardHook {
 public:
  KeyboardHook() {
    // Explicit zero-initialization for strict C++17 MSVC /permissive- portability
    // (prior to C++20 P0883R2, std::atomic default construction does not zero-init).
    for (auto& key : capturedAltKeys_) key.store(0, std::memory_order_relaxed);
  }
  ~KeyboardHook() { stop(); }
  KeyboardHook(const KeyboardHook&) = delete;
  KeyboardHook& operator=(const KeyboardHook&) = delete;

  bool start();
  void stop();

  // Lifecycle of StarCraft's in-game chat box as seen by the hook:
  //   - Closed: normal BlindCraft routing.
  //   - Pending: Sound RTS F7 pressed; waiting for StarCraft to confirm the
  //     chat box actually opened (typing keys are discarded safely).
  //   - Open: chat box confirmed open (or Classic Shift+Enter passed straight
  //     to StarCraft); typing passes through until Enter or Escape.
  enum class ChatState : uint8_t { Closed, Pending, Open };
  // Bounded timeout before an unconfirmed Sound RTS F7 open cancels itself so
  // the keyboard can never stay trapped if StarCraft ignores Enter.
  static constexpr uint64_t kChatPendingTimeoutMs = 1000;

  // Set by the game loop: consume keys only while a match is running.
  void setInGame(bool v);

  void setGameWindow(HWND w) {
    if (gameWindow_.exchange(w) != w) {
      cancelChatPending();
      invalidateKeyRepeats();
      invalidateLobbyHistory();
    }
  }
  bool isGameFocused() const {
    const HWND game = gameWindow_.load();
    return game != nullptr && GetForegroundWindow() == game;
  }
  ChatState chatState() const { return chat_.load(); }
  uint32_t chatPendingToken() const { return chatPendingToken_.load(); }
  // Transitions Pending -> Open once StarCraft's memory confirms chat opened
  // for the matching F7 attempt token. Returns false if pending was cancelled
  // or superseded by a newer attempt.
  bool confirmChatOpen(uint32_t token) {
    if (token == 0 || chatPendingToken_.load() != token) return false;
    ChatState expected = ChatState::Pending;
    if (!chat_.compare_exchange_strong(expected, ChatState::Open)) return false;
    invalidateKeyRepeats();
    return true;
  }
  // Transitions Pending -> Closed unconditionally (hook-side cancellation,
  // focus/window/mode change, or match end). Advances the token so any stale
  // ChatPending event still sitting in the queue is ignored.
  bool cancelChatPending() {
    ChatState expected = ChatState::Pending;
    if (!chat_.compare_exchange_strong(expected, ChatState::Closed)) return false;
    chatPendingToken_.fetch_add(1);
    invalidateKeyRepeats();
    return true;
  }
  // Transitions Pending -> Closed only if `token` is still the active attempt.
  bool cancelChatPending(uint32_t token) {
    if (token == 0 || chatPendingToken_.load() != token) return false;
    return cancelChatPending();
  }
  // While BlindCraft's setup menu is open over StarCraft, take every key.
  void setCaptureAll(bool v) {
    if (captureAll_.exchange(v) != v) {
      invalidateKeyRepeats();
      invalidateLobbyHistory();
    }
  }
  // Set on every frame of a screen being read. It lapses by itself when the
  // frames stop, as they do while a film plays or a mission loads, so the
  // keys that skip a film reach StarCraft.
  void setStarCraftKeys(StarCraftKeys v) {
    starCraftKeysMs_.store(GetTickCount64());
    if (starCraftKeys_.exchange(v) != v) {
      invalidateKeyRepeats();
      invalidateLobbyHistory();
    }
  }
  // Sound RTS controls (the default): F7 opens chat and Shift+Enter stays ours.
  // Classic controls: Shift+Enter opens StarCraft's chat line.
  void setRtsControls(bool v) {
    if (rts_.exchange(v) != v) {
      if (!v) cancelChatPending();
      invalidateKeyRepeats();
    }
  }
  // Registers the exact Alt combinations for the active control scheme; each
  // virtual key's mask distinguishes the four Ctrl/Shift combinations.
  // OS-critical shortcuts (Alt+Tab, Alt+F4) are always excluded so system
  // navigation never breaks.
  void setCapturedAltKeys(const std::array<uint8_t, 256>& masks);
  // While the Key bindings menu is capturing a new shortcut, swallow any
  // non-OS Alt combination (everything except Alt+Tab and Alt+F4) and suspend
  // chat-start triggers so they reach Session::captureKey() instead of
  // StarCraft.
  void setCapturingKey(bool v) {
    if (capturingKey_.exchange(v) != v) invalidateKeyRepeats();
  }
  bool isCapturingKey() const { return capturingKey_.load(std::memory_order_relaxed); }
  // Synthesizes a key only while the game is in the foreground. Returns true
  // if SendInput accepted both events (the hook ignores synthetic input).
  bool typeKeyIfFocused(uint16_t vk) const;
  // Post ordinary F10 messages directly to the focused StarCraft window.
  bool openNativeGameMenu() const;
  bool passthrough() const { return passthrough_.load(); }
  void setPassthrough(bool v);

  // Order release against hook routing and event publication. A queued key
  // wins over the release. `post` must only do a nonblocking native post;
  // it runs under the routing lock and must not call back into the hook.
  bool commitComboRelease(const std::function<bool()>& post);

  void invalidateKeyRepeats() { ++repeatEpoch_; }
  void invalidateLobbyHistory() { ++lobbyHistoryEpoch_; }
  bool currentLobbyHistory(const KeyEvent& e) const { return e.token == lobbyHistoryEpoch_.load(); }
  bool poll(KeyEvent& out);

 private:
  static LRESULT CALLBACK hookProc(int code, WPARAM wParam, LPARAM lParam);
  friend struct KeyboardHookTest;
  bool handle(WPARAM msg, const KBDLLHOOKSTRUCT& k);  // true = swallow
  bool route(WPARAM msg, const KBDLLHOOKSTRUCT& k, bool focused, bool ctrl, bool shift, uint64_t now);
  static bool postNativeGameMenu(HWND window);

  void pushLocked(const KeyEvent& e);
  void setPassthroughLocked(bool v);
  void threadMain(std::promise<bool>& ready);

  std::thread thread_;
  std::atomic<DWORD> threadId_{0};
  std::atomic<bool> started_{false};
  std::atomic<bool> inGame_{false};
  std::atomic<HWND> gameWindow_{nullptr};
  std::atomic<bool> passthrough_{false};
  std::atomic<ChatState> chat_{ChatState::Closed};
  std::atomic<uint64_t> chatPendingSinceMs_{0};
  std::atomic<uint32_t> chatPendingToken_{0};
  std::atomic<bool> captureAll_{false};
  std::atomic<bool> capturingKey_{false};
  std::atomic<bool> rts_{true};
  std::atomic<StarCraftKeys> starCraftKeys_{StarCraftKeys::None};
  std::atomic<uint64_t> starCraftKeysMs_{0};
  // One mask per virtual key 0..255, published by the game thread.
  std::atomic<uint8_t> capturedAltKeys_[256];
  KeyPresses presses_;
  std::array<bool, 256> modifiers_{};
  std::atomic<uint32_t> repeatEpoch_{0};
  std::atomic<uint32_t> lobbyHistoryEpoch_{0};
  std::mutex mutex_;
  std::deque<KeyEvent> queue_;

  static KeyboardHook* instance_;
};

} // namespace bc
