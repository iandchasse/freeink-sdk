#pragma once

#include <stdint.h>

namespace BoardConfig {

// Analog charge-status decoding (a charger's status pins encoded on one ADC pin).
enum class ChargeState : uint8_t { Unknown, OnBattery, Charging, Complete, ExternalIdle, NoBattery };

struct ChargeLadderWindow {
  uint16_t minMv;  // inclusive
  uint16_t maxMv;  // inclusive
  ChargeState state;
};

// A charge-status ladder on one ADC pin, read with no internal pulls at 11 dB. The
// node is slow, so it is sampled at most every minIntervalMs and not before
// settleAfterBootMs of uptime. A state changes after debounceSamples agreeing
// samples; readings outside every window keep the last state. Complete is
// reported only after completeStableSamples consecutive in-window samples, and
// in-window readings that swing by blinkDeltaMv or more report NoBattery (a
// charger blinking between two states with no cell). The first in-window
// sample after entering the Complete window may sit on the node's settling tail,
// so the swing is measured from the second one.
struct ChargeStatusLadder {
  int8_t pin = -1;
  uint8_t count = 0;
  ChargeLadderWindow windows[4] = {};
  uint16_t minIntervalMs = 1000;
  uint16_t settleAfterBootMs = 500;
  uint8_t debounceSamples = 2;
  uint8_t completeStableSamples = 8;
  uint16_t blinkDeltaMv = 70;
  uint8_t oversample = 16;
  // Consecutive readings outside every window after which the last state is
  // dropped and the ladder reports Unknown again. 0 = keep it indefinitely.
  uint8_t unknownHoldSamples = 0;
};

}  // namespace BoardConfig
