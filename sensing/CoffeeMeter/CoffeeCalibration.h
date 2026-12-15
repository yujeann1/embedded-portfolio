#pragma once
#include <stdint.h>

namespace coffee {
// Model fitted to A and B before sample C was measured.
constexpr double slopePerMicrosecond = 0.6146046605806653;
constexpr double interceptPercent = -12.681000536158765;

// The caller supplies a complete batch and the hardware timer resolution in Hz.
constexpr double moisturePercent(uint64_t totalTicks, unsigned count, uint32_t timerHz) {
  const double meanUs = double(totalTicks) * 1000000.0 / (double(count) * timerHz);
  return slopePerMicrosecond * meanUs + interceptPercent;
}
}
