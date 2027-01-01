// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>

namespace bc {

// Only watch creation screens of a process we launched in an automatic
// create/host mode. The LAN lobby can legitimately wait much longer.
class AutoMenuRecovery {
 public:
  bool observe(uint64_t now, std::optional<int> screen) {
    if (screen != screen_) {
      screen_ = screen;
      since_ = now;
    }
    return screen_ && now - since_ >= kWaitMs;
  }
  void reset() { *this = {}; }
  static constexpr uint64_t kWaitMs = 3000;

 private:
  std::optional<int> screen_;
  uint64_t since_ = 0;
};

}  // namespace bc