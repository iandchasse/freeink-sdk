// Fixed experimental panels must not produce probe traffic at boot or wake.
#undef NDEBUG
#include <Arduino.h>
#include <BoardConfig.h>
#include <XteinkDetect.h>
#include <esp_system.h>

#include <cassert>
#include <cstdio>
#include <cstring>

#if FREEINK_SILKSCREEN_576
constexpr auto EXPECTED_CONTROLLER = BoardConfig::DisplayController::SSD2677;
constexpr char EXPECTED_PROFILE[] = "silkscreen_576";
constexpr uint32_t EXPECTED_BYTES = 78200;
#elif FREEINK_SILKSCREEN_750
constexpr auto EXPECTED_CONTROLLER = BoardConfig::DisplayController::UC8179;
constexpr char EXPECTED_PROFILE[] = "silkscreen_750";
constexpr uint32_t EXPECTED_BYTES = 48000;
#elif FREEINK_SILKSCREEN_450_UC8279
constexpr auto EXPECTED_CONTROLLER = BoardConfig::DisplayController::UC8279;
constexpr char EXPECTED_PROFILE[] = "silkscreen";
constexpr uint32_t EXPECTED_BYTES = 48000;
#else
#error "Build with FREEINK_DEVICE_SILKSCREEN=1 and SILKSCREEN_PANEL_750=1 or SILKSCREEN_PANEL_576=1"
#endif

namespace {
unsigned ioCalls = 0;
esp_reset_reason_t resetReason = ESP_RST_POWERON;
}  // namespace
esp_reset_reason_t esp_reset_reason() { return resetReason; }
void pinMode(int, int) { ++ioCalls; }
void gpio_hold_dis(gpio_num_t) { ++ioCalls; }
void digitalWrite(int, int) { ++ioCalls; }
int digitalRead(int) {
  ++ioCalls;
  return HIGH;
}
void delay(unsigned long) { ++ioCalls; }
void delayMicroseconds(unsigned int) { ++ioCalls; }
unsigned long millis() { return 0; }

int main() {
  using namespace freeink;
  assert(BoardConfig::ACTIVE.displayController == EXPECTED_CONTROLLER);
  assert(!std::strcmp(BoardConfig::ACTIVE.name, EXPECTED_PROFILE));
  assert(BoardConfig::MAX_FRAMEBUFFER_BYTES == EXPECTED_BYTES);
  assert(BoardConfig::ACTIVE.displaySpiHz == 10000000);
  assert(BoardConfig::ACTIVE.display.busyPullUp);
  assert(FREEINK_SILKSCREEN_450_UC8279 || !BoardConfig::ACTIVE.display.busyPullDown);
  assert(BoardConfig::hasFrontButtons());
  assert(BoardConfig::hasTouch() == bool(FREEINK_SILKSCREEN_450_UC8279));
  for (auto reason : {ESP_RST_POWERON, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SW}) {
    resetReason = reason;
    BoardConfig::selectDevice(BoardConfig::Board::Silkscreen);
    ioCalls = 0;
    uint8_t ver[5] = {9, 9, 9, 9, 9}, flg = 9;
    assert(detectXteinkDisplayController(ver, &flg) == DisplayControllerVerdict::PrimaryAssumed);
    assert(!applyXteinkDisplayController());
    assert(displayControllerSource() == DisplayControllerSource::Forced && !displayControllerCached());
    forgetCachedDisplayController();
    for (uint8_t value : ver) assert(value == 0);
    assert(flg == 0 && ioCalls == 0);
    assert(BoardConfig::ACTIVE.displayController == EXPECTED_CONTROLLER);
    assert(!getXteinkDisplayProbeDiag().valid);
  }
  std::printf("%s: fixed controller, preserved board policy and no boot/wake probe traffic passed\n", EXPECTED_PROFILE);
}
