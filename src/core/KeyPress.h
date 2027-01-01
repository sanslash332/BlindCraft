// BlindCraft - lifetime of a physical key press, independent of Win32.
// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>

namespace bc {

class KeyPresses {
 public:
  enum class Repeat { Fresh, Pass, Suppress, Dispatch };

  void begin(uint8_t vk, bool consumed, bool repeatable, uint32_t combo, uint64_t context) {
    held_[vk] = {true, consumed, repeatable, combo, context};
  }

  Repeat repeat(uint8_t vk, uint32_t combo, uint64_t context, bool canDispatch) {
    auto& press = held_[vk];
    if (!press.down) return Repeat::Fresh;
    if (!press.consumed) return Repeat::Pass;
    if (!canDispatch || combo != press.combo || context != press.context) press.repeatable = false;
    return press.repeatable ? Repeat::Dispatch : Repeat::Suppress;
  }

  bool release(uint8_t vk) {
    const bool consumed = held_[vk].consumed;
    held_[vk] = {};
    return consumed;
  }

 private:
  struct Press {
    bool down = false, consumed = false, repeatable = false;
    uint32_t combo = 0;
    uint64_t context = 0;
  };
  std::array<Press, 256> held_{};
};

}  // namespace bc