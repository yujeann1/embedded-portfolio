#pragma once
#include "ButtonGate.h"

// These tests execute at COMPILE TIME against the production state machine.
namespace gate_tests {
constexpr bool heldAtBoot() {
  ButtonGate g;
  g.reset(false, 0);
  if (g.update(false, 3000)) return false;
  if (g.update(true, 3001) || g.update(true, 3021)) return false;
  if (g.update(false, 3022)) return false;
  return g.update(false, 3042) && !g.update(false, 7000);
}
constexpr bool bounceAndHold() {
  ButtonGate g;
  g.reset(true, 0);
  if (g.update(true, 20)) return false;
  if (g.update(false, 21) || g.update(true, 26) || g.update(false, 30)) return false;
  if (g.update(false, 49) || !g.update(false, 50)) return false;
  if (g.update(false, 3000)) return false;
  // Release bounce must not re-arm a held button.
  if (g.update(true, 3001) || g.update(false, 3008) || g.update(false, 3030)) return false;
  if (g.update(true, 3040) || g.update(true, 3060) || g.update(false, 3061)) return false;
  return g.update(false, 3081) && !g.update(false, 5000);
}
constexpr bool discardBusyPress() {
  ButtonGate g;
  g.reset(true, 0);
  g.update(true, 20);
  g.update(false, 21);
  if (!g.update(false, 41)) return false;
  // Measurement runs; a new press is still held when it ends.
  g.reset(false, 1000);
  if (g.update(false, 2000)) return false;
  g.update(true, 2001);
  g.update(true, 2021);
  g.update(false, 2022);
  return g.update(false, 2042);
}
constexpr bool clockWrap() {
  ButtonGate g;
  g.reset(true, 0xFFFFFFF0U);
  if (g.update(true, 5U) || g.update(false, 6U) || g.update(false, 25U)) return false;
  return g.update(false, 26U);
}
static_assert(heldAtBoot(), "Held-at-boot/held-button test failed");
static_assert(bounceAndHold(), "Bounce/hold/release test failed");
static_assert(discardBusyPress(), "Busy press must not queue another result");
static_assert(clockWrap(), "Debounce clock wrap test failed");
}
