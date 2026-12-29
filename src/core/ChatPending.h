// BlindCraft - portable state machine for F7 pending chat confirmation.
// SPDX-License-Identifier: MIT
//
// In Sound RTS controls, F7 asks StarCraft to open its in-game chat box by
// having the main loop synthesize Enter (vkey::Return). We never treat a
// successful SendInput or a fixed sleep as confirmation that chat opened:
// instead we wait for StarCraft's own chat-mode memory flag (0x0068C144 via
// StarCraftMemory::chatOpen()) while KeyboardHook discards typing keys so
// they can never leak as StarCraft hotkeys or BlindCraft commands.
//
// Design rationale:
//   - Kept header-only in src/core/ with zero Win32/BWAPI dependencies so
//     focus loss, unreadable memory, timeout, Escape cancellation, match end,
//     and confirmation transitions are deterministically unit-tested on any OS.
#pragma once

#include <cstdint>
#include <optional>

namespace bc {

class PendingChatOpener {
 public:
  enum class Decision : uint8_t {
    None,         // Still waiting (or no pending open is active).
    SendEnter,    // Focus verified and StarCraft chat is closed: send Enter now.
    ConfirmOpen,  // StarCraft confirmed chat is open: transition hook & announce.
    Cancel,       // Aborted (focus lost, unreadable memory, timeout, or match end).
  };

  explicit PendingChatOpener(uint64_t timeoutMs = 1000) : timeoutMs_(timeoutMs) {}

  bool active() const { return active_; }

  void cancel() { active_ = false; }

  // Starts a Sound RTS F7 chat-open attempt when the main loop receives
  // KeyEvent::Kind::ChatPending.
  //   - `isFocused`: StarCraft is currently the foreground window.
  //   - `chatOpen`: StarCraftMemory::chatOpen() result (nullopt if unreadable).
  Decision begin(uint64_t nowMs, bool isFocused, std::optional<bool> chatOpen) {
    active_ = false;
    if (!isFocused || !chatOpen.has_value()) return Decision::Cancel;
    if (*chatOpen) return Decision::ConfirmOpen;
    active_ = true;
    startedMs_ = nowMs;
    return Decision::SendEnter;
  }

  // Advances an in-flight chat-open attempt on each main-loop iteration until
  // StarCraft confirms chat is open or a cancellation/timeout condition fires.
  Decision poll(uint64_t nowMs, bool inGame, bool hookStillPending, bool isFocused,
                std::optional<bool> chatOpen) {
    if (!active_) return Decision::None;
    if (!inGame || !hookStillPending || !isFocused || !chatOpen.has_value()) {
      active_ = false;
      return Decision::Cancel;
    }
    if (*chatOpen) {
      active_ = false;
      return Decision::ConfirmOpen;
    }
    if (nowMs >= startedMs_ && nowMs - startedMs_ >= timeoutMs_) {
      active_ = false;
      return Decision::Cancel;
    }
    return Decision::None;
  }

 private:
  uint64_t timeoutMs_ = 1000;
  uint64_t startedMs_ = 0;
  bool active_ = false;
};

}  // namespace bc
