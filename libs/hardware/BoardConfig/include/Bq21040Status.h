#pragma once

#include "ChargeStatusLadder.h"

// Reader Rev 1.04 R70/R17/R67, U2 ST and U11 CHG. TI SLUSCE2D §8.3.11.
// A temperature pause can leave CHG asserted. Top-up and an empty socket
// after removal can share the same status and P+ as a terminated cell.
namespace bq21040 {

using State = BoardConfig::ChargeState;

constexpr BoardConfig::ChargeStatusLadder readerLadder() {
  BoardConfig::ChargeStatusLadder ladder{};
  ladder.pin = 9;
  ladder.count = 3;
  ladder.windows[0] = {2601, UINT16_MAX, State::ExternalIdle};
  ladder.windows[1] = {1800, 2600, State::OnBattery};
  ladder.windows[2] = {800, 1350, State::Charging};
  ladder.minIntervalMs = 1000;
  ladder.settleAfterBootMs = 500;
  ladder.debounceSamples = 2;
  ladder.oversample = 16;
  ladder.unknownHoldSamples = 30;
  return ladder;
}

// Both charger assemblies share the upper three bands. Only the TP4056 has
// the separate STDBY band; its existing stable/blinking decoder remains useful.
constexpr BoardConfig::ChargeStatusLadder compatibleReaderLadder() {
  auto ladder = readerLadder();
  ladder.count = 4;
  ladder.windows[3] = {350, 700, State::Complete};
  return ladder;
}

enum class Evidence : uint8_t {
  Unknown,
  MuxBattery,
  ChgAsserted,
  LowNode,
  ChargeOffLow,
  FullTopupOrRemoved,
  AboveExpected
};

constexpr uint16_t LOW_NODE_MV = 1000;
constexpr uint16_t FULL_NODE_MIN_MV = 3950;
constexpr uint16_t MAX_EXPECTED_MV = 4250;

constexpr Evidence evidence(State state, uint16_t pplusMv) {
  if (state == State::OnBattery) return Evidence::MuxBattery;
  if (state == State::Charging) return Evidence::ChgAsserted;
  if (state != State::ExternalIdle) return Evidence::Unknown;
  if (pplusMv < LOW_NODE_MV) return Evidence::LowNode;
  if (pplusMv < FULL_NODE_MIN_MV) return Evidence::ChargeOffLow;
  if (pplusMv <= MAX_EXPECTED_MV) return Evidence::FullTopupOrRemoved;
  return Evidence::AboveExpected;
}

// CHG and mux state cannot establish the current reserve for flash erase/program.
constexpr bool blocksWrite(uint16_t pplusMv, uint16_t floorMv) {
  return floorMv != 0 && (pplusMv < floorMv || pplusMv > MAX_EXPECTED_MV);
}

constexpr const char* name(Evidence e) {
  switch (e) {
    case Evidence::MuxBattery:
      return "mux_battery";
    case Evidence::ChgAsserted:
      return "chg_asserted";
    case Evidence::LowNode:
      return "low_node";
    case Evidence::ChargeOffLow:
      return "charge_off_low";
    case Evidence::FullTopupOrRemoved:
      return "full_topup_or_removed";
    case Evidence::AboveExpected:
      return "above_expected";
    default:
      return "unknown";
  }
}

}  // namespace bq21040
