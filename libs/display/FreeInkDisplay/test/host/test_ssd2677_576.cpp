#undef NDEBUG
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>

#include "esp_heap_caps.h"
#define private public
#include "FreeInkDisplay.h"
#undef private
#include "src/driver/Ssd2677Driver.h"

void delay(unsigned long) {}
unsigned long millis() { return 0; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
void gpio_hold_dis(gpio_num_t) {}

namespace {
using namespace freeink;
using Bytes = std::vector<uint8_t>;
constexpr uint16_t WIDTH = BoardConfig::DEFAULT_DEVICE.displayWidth;
constexpr uint16_t HEIGHT = BoardConfig::DEFAULT_DEVICE.displayHeight;
constexpr uint32_t FRAME_BYTES = static_cast<uint32_t>(WIDTH / 8) * HEIGHT;

bool has(const EpdBus& bus, uint8_t command) {
  return std::any_of(bus.writes.begin(), bus.writes.end(),
                     [command](const auto& write) { return write.command == command; });
}

const Bytes& payload(const EpdBus& bus, uint8_t command) {
  const auto write = std::find_if(bus.writes.begin(), bus.writes.end(),
                                  [command](const auto& entry) { return entry.command == command; });
  assert(write != bus.writes.end());
  return write->bytes;
}

void expectPaint(const EpdBus& bus, bool fast) {
  const Bytes commands = fast ? Bytes{0x50, 0xE0, 0xA5, 0x04, 0x83, 0x10, 0x12, 0x02}
                              : Bytes{0x50, 0xE0, 0xE6, 0xA5, 0x04, 0x83, 0x10, 0x12, 0x02};
  assert(bus.writes.size() == commands.size());
  for (size_t i = 0; i < commands.size(); ++i) assert(bus.writes[i].command == commands[i]);
  assert(payload(bus, 0x50).front() == (fast ? 0x97 : 0x77));
  assert(payload(bus, 0xE0).front() == (fast ? 0x00 : 0x02));
  if (!fast) assert(payload(bus, 0xE6) == Bytes{0xF1});
  const Bytes window{0,
                     0,
                     static_cast<uint8_t>((WIDTH - 1) >> 8),
                     static_cast<uint8_t>(WIDTH - 1),
                     0,
                     0,
                     static_cast<uint8_t>((HEIGHT - 1) >> 8),
                     static_cast<uint8_t>(HEIGHT - 1),
                     static_cast<uint8_t>(fast)};
  assert(payload(bus, 0x83) == window);
  assert(payload(bus, 0x10).size() == FRAME_BYTES * 2 && bus.writes[commands.size() - 3].transactions == 1);
  assert(payload(bus, 0x12) == Bytes{0x00} && payload(bus, 0x02) == Bytes{0x00});
}
}  // namespace

int main() {
  using namespace freeink;
  FreeInkDisplay display(13, 12, 14, 21, 47, 48);
  display.begin();
  auto& bus = display._bus;
  assert(display._driver == &ssd2677Driver());
  assert(display.getDisplayWidth() == WIDTH && display.getDisplayHeight() == HEIGHT);
  assert(display._driver->geometry().bufferSize == FRAME_BYTES);
  assert(display._driver->busyPolarity() == BusyPolarity::ActiveLowReady);
  assert(display._driver->spiHz() == 10000000);
  assert(!display.supportsAsyncRefresh() && !display.grayscaleCapabilities().supported());
  assert(!display.grayscaleCapabilities(GrayscaleMode::Absolute).supported());
  assert((payload(bus, 0x61) == Bytes{static_cast<uint8_t>(WIDTH >> 8), static_cast<uint8_t>(WIDTH),
                                      static_cast<uint8_t>(HEIGHT >> 8), static_cast<uint8_t>(HEIGHT)}));
  assert((payload(bus, 0x06) == Bytes{0x0F, 0x8B, 0x9C, 0xC1}));
  assert(!has(bus, 0x04));

  display.frameBuffer[0] = 0x80;
  display.frameBuffer[FRAME_BYTES - 1] = 0x01;
  bus.clear();
  display.displayBuffer(FreeInkDisplay::FAST_REFRESH);
  expectPaint(bus, false);
  assert(payload(bus, 0x10).front() == 0xC0 && payload(bus, 0x10).back() == 0x03);

  display.frameBuffer[0] = 0x40;
  bus.clear();
  display.displayBuffer(FreeInkDisplay::FAST_REFRESH);
  expectPaint(bus, true);
  assert(payload(bus, 0x10).front() == 0x90 && payload(bus, 0x10).back() == 0x03);

  bus.clear();
  display.displayBuffer(FreeInkDisplay::HALF_REFRESH);
  expectPaint(bus, false);
  bus.clear();
  display.copyGrayscaleLsbBuffers(display.frameBuffer);
  display.copyGrayscaleMsbBuffers(display.frameBuffer);
  display.displayGrayBuffer(true);
  assert(bus.writes.empty());

  for (const uint8_t stuck : {0x04, 0x12, 0x02}) {
    bus.clear();
    bus.holdBusyAfter = stuck;
    const auto resets = bus.resets;
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH);
    assert(bus.resets == resets + 1);
    assert(bus.writes.back().command == stuck);
    bus.holdBusyAfter = 0xff;
    bus.clear();
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH);
    assert(has(bus, 0x61) && has(bus, 0x04) && payload(bus, 0xE6) == Bytes{0xF1});
    assert(bus.writes.back().command == 0x02);
  }

  bus.clear();
  display._driver->deepSleep(bus);
  assert(payload(bus, 0x07) == Bytes{0xA5});
  display.begin();
  bus.clear();
  display.displayBuffer(FreeInkDisplay::FAST_REFRESH);
  expectPaint(bus, false);

  fakeHeapCapsFail = true;
  Ssd2677Driver noHistory;
  bus.clear();
  noHistory.begin(bus);
  for (int i = 0; i < 2; ++i) {
    bus.clear();
    noHistory.display(bus, display.frameBuffer, nullptr, RefreshMode::Fast, false);
    expectPaint(bus, false);
  }
  std::printf("Silkscreen SSD2677 %ux%u: geometry, OTP, packing, history, timeout, sleep and fallback passed\n", WIDTH,
              HEIGHT);
}
