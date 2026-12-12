#include <cstdio>

#include "../../../BoardConfig/include/Bq21040Status.h"
#include "../../include/ChargeLadderDecoder.h"

using Decoder = freeink::battery_detail::ChargeLadderDecoder<BoardConfig::ChargeLadderWindow>;
using bq21040::Evidence;
using bq21040::State;

int main() {
  constexpr auto ladder = bq21040::readerLadder();
  constexpr auto compatible = bq21040::compatibleReaderLadder();
  static_assert(compatible.count == 4 && compatible.windows[3].state == State::Complete,
                "one build retains TP4056 STDBY beside the shared bands");
  const Decoder::Params p = {ladder.windows,         ladder.count,
                             ladder.debounceSamples, ladder.completeStableSamples,
                             ladder.blinkDeltaMv,    ladder.unknownHoldSamples};
  const Decoder::Params combined = {compatible.windows,         compatible.count,
                                    compatible.debounceSamples, compatible.completeStableSamples,
                                    compatible.blinkDeltaMv,    compatible.unknownHoldSamples};
  unsigned checks = 0;
  unsigned failures = 0;
  auto check = [&](bool ok, const char* what, int mv) {
    ++checks;
    if (!ok) {
      ++failures;
      std::printf("FAIL %s at %d mV\n", what, mv);
    }
  };

  for (int mv = 0; mv <= 3600; ++mv) {
    const auto expected = mv > 2600                 ? State::ExternalIdle
                          : mv >= 1800              ? State::OnBattery
                          : mv >= 800 && mv <= 1350 ? State::Charging
                                                    : State::Unknown;
    check(Decoder::classify(p, mv) == expected, "USB_STAT", mv);
    check(Decoder::classify(combined, mv) == (mv >= 350 && mv <= 700 ? State::Complete : expected),
          "compatible USB_STAT", mv);
  }
  for (int mv = 0; mv <= 4600; ++mv) {
    check(bq21040::blocksWrite(mv, 3600) == (mv < 3600 || mv > 4250), "strict firmware-write window", mv);
    const auto expected = mv < 1000    ? Evidence::LowNode
                          : mv < 3950  ? Evidence::ChargeOffLow
                          : mv <= 4250 ? Evidence::FullTopupOrRemoved
                                       : Evidence::AboveExpected;
    check(bq21040::evidence(State::ExternalIdle, mv) == expected, "P+", mv);
    check(bq21040::evidence(State::OnBattery, mv) == Evidence::MuxBattery, "mux", mv);
    check(bq21040::evidence(State::Charging, mv) == Evidence::ChgAsserted, "CHG", mv);
    check(bq21040::evidence(State::Unknown, mv) == Evidence::Unknown, "indeterminate", mv);
  }

  Decoder d;
  const int stages[] = {2200, 1115, 2200, 954, 3300};
  for (int mv : stages) {
    const auto previous = d.state();
    check(d.feed(p, mv) == previous, "single sample cannot switch", mv);
    check(d.feed(p, mv) == Decoder::classify(p, mv), "second sample switches", mv);
  }
  for (int i = 1; i <= 35; ++i) {
    const int mv = (i % 2) ? 550 : 410;
    check(d.feed(p, mv) == (i < 30 ? State::ExternalIdle : State::Unknown), "legacy blink rejected", mv);
  }
  std::printf("BQ21040 Rev 1.04: %u checks, %u failures\n", checks, failures);
  return failures != 0;
}
