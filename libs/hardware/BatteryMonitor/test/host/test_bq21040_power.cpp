#include <Arduino.h>
#include <BatteryMonitor.h>
#include <BoardConfig.h>

#include <cstdio>
#include <initializer_list>
#include <vector>

bool hostI2cRead(uint8_t, uint8_t, uint8_t*, size_t) { return false; }
bool hostI2cWrite(uint8_t, const std::vector<uint8_t>&) { return false; }

// Each tick independently drives the real status-ladder ADC and the P+ divider.
int main() {
  BoardConfig::ACTIVE = BoardConfig::SILKSCREEN;
  BatteryMonitor monitor;
  int checks = 0, failures = 0;
  auto check = [&](bool ok, const char* label) {
    ++checks;
    if (!ok) {
      ++failures;
      std::printf("FAIL %s\n", label);
    }
  };
  bool known = false;
  auto tick = [&](int stat, int pplus) {
    hostMillis += 1000;
    hostChargeAdcMv = stat;
    hostAdcMv = pplus / 2;
    BatteryMonitor::pollChargeStatus();
    hostAdcMv = pplus / 2;
    return monitor.isBelowCutoff(&known);
  };
  tick(954, 3200);
  tick(954, 3200);
  check(tick(954, 3200) && known, "weak USB cannot suppress cutoff");
  check(monitor.isCharging() && !monitor.readStatus().chargingKnown, "CHG observed, current unmeasured");
  tick(3300, 0);
  check(!tick(3300, 0) && !known && BatteryMonitor::confirmedExternalIdle(), "cold-empty USB can run");
  check(!monitor.readStatus().chargingKnown, "top-up and termination ambiguous");
  tick(1500, 0);
  check(known && !BatteryMonitor::confirmedExternalIdle(), "out-of-window raw invalidates retained idle");
  tick(1500, 0);
  check(tick(1500, 0), "near zero and unknown source fails closed");
  tick(3300, 3200);
  tick(3300, 3200);
  check(!tick(3300, 3200) && !known, "confirmed USB carries the reader with a connected low cell");
  hostMillis += 1501;
  check(!BatteryMonitor::confirmedExternalIdle(), "old high sample expires");
  hostChargeAdcMv = 3300;
  check(!monitor.isBelowCutoff(&known) && !known && BatteryMonitor::confirmedExternalIdle(),
        "cutoff resamples USB status during blocking work such as an OTA transfer");
  tick(954, 3200);
  tick(954, 3200);
  check(tick(954, 3200) && known, "loss of USB mux confirmation re-enables the battery cutoff");

  tick(3300, 4200);
  tick(3300, 4200);
  hostChargeAdcMv = 3300;
  check(BatteryMonitor::confirmedExternalIdle(true), "write gate corroborates high USB now");
  hostChargeAdcMv = 954;
  check(!BatteryMonitor::confirmedExternalIdle(true), "fresh read rejects a source lost within the cache interval");
  check(BatteryMonitor::confirmedExternalIdle(), "fresh check does not advance the debouncer");

  for (int i = 0; i < 12; ++i) tick(550, 4200);
  check(BatteryMonitor::chargeStatus() == BoardConfig::ChargeState::Complete && !known,
        "older TP4056 stable STDBY still publishes Complete and exempts external power");
  check(monitor.readStatus().chargingKnown && !monitor.isCharging(), "legacy Complete is not active charging");
  for (int i = 0; i < 12; ++i) tick(i % 2 ? 410 : 550, 4200);
  check(BatteryMonitor::chargeStatus() == BoardConfig::ChargeState::NoBattery && !known,
        "older TP4056 empty-socket blink remains available");

  tick(2200, 3200);
  tick(2200, 3200);
  bool cutoff = false;
  for (int i = 0; i < 420; ++i) cutoff = tick(550, 3200);
  check(BatteryMonitor::chargeStatus() == BoardConfig::ChargeState::OnBattery && known && cutoff,
        "legacy Complete clamped on a low pack retains trend disproof and cutoff");
  tick(2200, 4200);
  tick(2200, 4200);

  // A different board using the pre-existing generic ladder keeps its external-power exemption.
  BoardConfig::ACTIVE.board = BoardConfig::Board::XteinkX3;
  tick(1115, 3200);
  check(!tick(1115, 3200) && !known, "other board keeps generic charging exemption");
  std::printf("Real BatteryMonitor BQ21040 and legacy power paths: %d checks, %d failures\n", checks, failures);
  return failures != 0;
}
