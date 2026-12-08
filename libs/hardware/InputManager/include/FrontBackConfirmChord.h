#pragma once

#include <cstdint>

#include "AdcLadderDecode.h"

namespace freeink::input_detail {

// Silkscreen IO1: 20k || 56k against a 10k pull-up is nominally 1966 mV.
// Stay below the clean Select window (2075 mV); verify this band on hardware.
class FrontBackConfirmChord {
 public:
  static constexpr int MIN_MV = 1850;
  static constexpr int MAX_MV = 2050;
  static constexpr uint32_t QUALIFY_MS = 40;
  static constexpr uint32_t HOLD_MS = 750;

  static bool matches(int mv, int decoded, int raw) {
    return decoded == ADC_LADDER_UNCLEAN && raw < ADC_LADDER_RAW_SATURATED && mv >= MIN_MV && mv <= MAX_MV;
  }

  void beginFrame() {
    triggered = false;
    blocked = consumesContact();
  }

  void sample(bool chordLevel, bool released, uint32_t now) {
    switch (phase) {
      case Phase::Idle:
        if (chordLevel) {
          phase = Phase::Qualifying;
          started = now;
        }
        break;
      case Phase::Qualifying:
        if (!chordLevel) {
          phase = Phase::Idle;
        } else if (now - started >= QUALIFY_MS) {
          phase = Phase::Holding;
        }
        break;
      case Phase::Holding:
        if (!chordLevel) {
          phase = released ? Phase::Idle : Phase::Cancelled;
        } else if (now - started >= HOLD_MS) {
          phase = Phase::Armed;
        }
        break;
      case Phase::Armed:
        if (released) {
          triggered = true;
          phase = Phase::Idle;
        }
        break;
      case Phase::Cancelled:
        if (released) phase = Phase::Idle;
        break;
    }
    // Consume the terminal release frame as well as the held contact.
    blocked = blocked || consumesContact();
  }

  bool blocksInput() const { return blocked; }
  bool wasTriggered() const { return triggered; }
  void reset() { *this = {}; }

 private:
  enum class Phase : uint8_t { Idle, Qualifying, Holding, Armed, Cancelled };
  uint32_t started = 0;
  Phase phase = Phase::Idle;
  bool blocked = false;
  bool triggered = false;

  bool consumesContact() const {
    switch (phase) {
      case Phase::Idle:
      case Phase::Qualifying:
        return false;
      case Phase::Holding:
      case Phase::Armed:
      case Phase::Cancelled:
        return true;
    }
    return false;
  }
};

static_assert(sizeof(FrontBackConfirmChord) <= 12, "Keep the front-key chord state bounded");

}  // namespace freeink::input_detail
