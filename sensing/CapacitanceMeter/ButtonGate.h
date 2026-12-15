#pragma once
#include <stdint.h>

// One event after a stable press. Must first observe a stable release.
// Call reset AFTER a blocking measurement: presses during busy time are not queued.
class ButtonGate {
 public:
  constexpr void reset(bool high, uint32_t now) {
    lastHigh_ = high;
    changedAt_ = now;
    released_ = false;
  }
  constexpr bool update(bool high, uint32_t now) {
    if (high != lastHigh_) {
      lastHigh_ = high;
      changedAt_ = now;
    }
    if (uint32_t(now - changedAt_) < 20) return false;
    if (high) { released_ = true; return false; }
    if (released_) { released_ = false; return true; }
    return false;
  }
 private:
  bool lastHigh_ = true;
  bool released_ = false;
  uint32_t changedAt_ = 0;
};
