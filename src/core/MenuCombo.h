// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>

namespace bc {

// The timed part of a native combo change, independent of how the game is
// observed or how clicks are sent. Advance it only with a fresh observation.
class MenuCombo {
 public:
  struct Popup {
    int first, visible, count, highlighted;
    bool destinationVisible;
  };
  enum class Action { Wait, Move, ScrollUp, ScrollDown, Release, Done, Cancelled, Failed };

  MenuCombo(int target, int original, uint64_t now) : target_(target), original_(original), deadline_(now + 1500) {}
  int destination() const { return cancelled_ ? original_ : target_; }
  void cancel();
  bool closing() const { return stage_ == Stage::Closing; }
  // Call only after the platform has successfully posted the release.
  void released() { stage_ = Stage::Closing; }
  // `parentSelection` is present only when the expected parent is back in
  // front. Never release over a row until its native highlight is observed.
  Action observe(uint64_t now, std::optional<int> parentSelection, std::optional<Popup> popup);

 private:
  enum class Stage { Opening, Choosing, Closing };
  int target_;
  int original_;
  uint64_t deadline_;
  Stage stage_ = Stage::Opening;
  bool cancelled_ = false;
  std::optional<int> movedFrom_;
  std::optional<int> scrolledFrom_;
};

}  // namespace bc