// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

namespace bc {

// One safe focus attempt per continuous opportunity, not per frame.
class MenuFocusAttempt {
 public:
  bool canStart() const { return !attempted_; }
  void begin(uint64_t now, bool posted) {
    attempted_ = true;
    deadline_ = posted ? now + 500 : 0;
  }
  bool timedOut(uint64_t now) {
    if (!deadline_ || now < deadline_) return false;
    deadline_ = 0;
    return true;
  }
  void reset() { *this = {}; }

 private:
  bool attempted_ = false;
  uint64_t deadline_ = 0;
};

}  // namespace bc