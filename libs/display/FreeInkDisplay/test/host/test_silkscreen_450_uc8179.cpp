#undef NDEBUG
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "esp_heap_caps.h"
#define private public
#include "FreeInkDisplay.h"
#undef private
#include "src/driver/Uc8179Driver.h"

unsigned long fakeMillis = 0;
void delay(unsigned long ms) { fakeMillis += ms; }
unsigned long millis() { return fakeMillis; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
int digitalRead(int) { return HIGH; }
void gpio_hold_dis(gpio_num_t) {}

int main() {
  using namespace freeink;
  FreeInkDisplay display(13, 12, 14, 21, 47, 48);
  display.begin();
  assert(display._driver == &uc8179Driver());
  assert(std::strcmp(display.getControllerName(), "UC8179") == 0);
  assert(display.getDisplayWidth() == 800 && display.getDisplayHeight() == 480);
  assert(display._driver->geometry().bufferSize == 48000);
  assert(display._driver->spiHz() == 10000000);
  assert(BoardConfig::DEFAULT_DEVICE.displayProbe.forced);
  auto& bus = display._bus;
  const auto tres =
      std::find_if(bus.writes.begin(), bus.writes.end(), [](const auto& write) { return write.command == 0x61; });
  assert(tres != bus.writes.end() && (tres->bytes == std::vector<uint8_t>{0x03, 0x20, 0x02, 0x58}));
  bus.clear();
  display.displayBuffer(FreeInkDisplay::FULL_REFRESH, true);
  for (const uint8_t command : {0x04, 0x13, 0x12, 0x02}) {
    assert(std::any_of(bus.writes.begin(), bus.writes.end(),
                       [command](const auto& write) { return write.command == command; }));
  }
  bus.clear();
  display._driver->deepSleep(bus);
  assert(std::any_of(bus.writes.begin(), bus.writes.end(), [](const auto& write) {
    return write.command == 0x07 && write.bytes == std::vector<uint8_t>{0xA5};
  }));
  std::puts("Silkscreen 4.5 UC8179: forced X4 driver, 800x480 geometry, initialization, full refresh and sleep passed");
}
