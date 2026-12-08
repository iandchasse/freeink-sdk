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
#include "src/driver/Uc8279Driver.h"

unsigned long fakeMillis = 0;
int busyLevel = LOW;
void delay(unsigned long ms) { fakeMillis += ms; }
unsigned long millis() { return fakeMillis; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
int digitalRead(int) { return busyLevel; }
void gpio_hold_dis(gpio_num_t) {}

using namespace freeink;

const EpdBus::Write& last(const EpdBus& bus, uint8_t command) {
  auto found = std::find_if(bus.writes.rbegin(), bus.writes.rend(),
                            [command](const auto& write) { return write.command == command; });
  assert(found != bus.writes.rend());
  return *found;
}

bool has(const EpdBus& bus, uint8_t command) {
  return std::any_of(bus.writes.begin(), bus.writes.end(),
                     [command](const auto& write) { return write.command == command; });
}

// FNV-1a of the five raw tables in manufacturer reference V0.1, independent of driver constants.
uint64_t bankHash(const EpdBus& bus) {
  uint64_t hash = UINT64_C(14695981039346656037);
  for (uint8_t command = 0x20; command <= 0x24; ++command) {
    const auto& bytes = last(bus, command).bytes;
    assert(bytes.size() == 42);
    for (uint8_t byte : bytes) hash = (hash ^ byte) * UINT64_C(1099511628211);
  }
  return hash;
}

#if FREEINK_SILKSCREEN_UC8279_AA
#include "test_silkscreen_450_uc8279_aa.h"
#endif

int main() {
  FreeInkDisplay display(13, 12, 14, 21, 47, 48);
#if FREEINK_SILKSCREEN_426
  // The normal image starts on SSD1677; the boot probe changes only the controller.
  display.begin();
  assert(std::strcmp(display.getControllerName(), "SSD1677") == 0);
  assert(display._panelSel == FreeInkDisplay::PanelSel::X4);
  assert(display._driver->spiHz() == 20000000);
  assert(display.getDisplayWidth() == 800 && display.getDisplayHeight() == 480);
  assert(!BoardConfig::DEFAULT_DEVICE.displayProbe.forced);
  BoardConfig::ACTIVE.displayController = BoardConfig::DisplayController::UC8279;
  display._bus.clear();
#endif
  display.begin();
  auto& bus = display._bus;
  assert(display._driver == &uc8279Driver());
  assert(display._panelSel == FreeInkDisplay::PanelSel::X3);
  assert(std::strcmp(BoardConfig::ACTIVE.name, "silkscreen") == 0);
  assert(std::strcmp(display.getControllerName(), "UC8279") == 0);
  assert(display.getDisplayWidth() == 800 && display.getDisplayHeight() == 480);
  assert(display.getBufferSize() == 48000 && display._driver->geometry().bufferSize == 48000);
  assert(display._driver->spiHz() == 10000000);
  assert(BoardConfig::DEFAULT_DEVICE.displayProbe.forced == !bool(FREEINK_SILKSCREEN_426));
  assert(BoardConfig::hasTouch());
  for (auto mode : {GrayscaleMode::Overlay, GrayscaleMode::Absolute, GrayscaleMode::Direct})
    assert(display.grayscaleCapabilities(mode).supported() == bool(FREEINK_SILKSCREEN_UC8279_AA));
  assert(last(bus, 0x00).bytes == (std::vector<uint8_t>{0x3F, 0x4A}));
  assert(last(bus, 0x01).bytes == (std::vector<uint8_t>{0x43, 0, 0x78, 0x78, 0x17}));
  assert(last(bus, 0x82).bytes == std::vector<uint8_t>{0x2A});
  assert(last(bus, 0x06).bytes == (std::vector<uint8_t>{0x25, 0x25, 0x3C}));
  assert(last(bus, 0x61).bytes == (std::vector<uint8_t>{0x03, 0x20, 0x02, 0x58}));
  assert(last(bus, 0x90).bytes == (std::vector<uint8_t>{0, 0, 3, 0x1F, 0, 0, 1, 0xDF, 1}));
  assert(last(bus, 0x50).bytes == std::vector<uint8_t>{0xD7});
  assert(last(bus, 0x30).bytes == std::vector<uint8_t>{0x0F});
  assert(last(bus, 0xE1).bytes == std::vector<uint8_t>{0x02});
  assert(last(bus, 0x03).bytes == std::vector<uint8_t>{0x20});
  assert(!has(bus, 0xA1) && !has(bus, 0xA2));

  std::vector<uint8_t> expected(48000);
  for (unsigned y = 0; y < 480; ++y) {
    std::fill_n(display.frameBuffer + y * 100, 100, static_cast<uint8_t>(y));
    std::fill_n(expected.begin() + (479 - y) * 100, 100, static_cast<uint8_t>(y));
  }
  bus.assertBusyOnRefresh = true;
  for (int paint = 0; paint < 3; ++paint) {
    bus.clear();
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH, false);
    assert(last(bus, 0x13).bytes == expected && last(bus, 0x10).bytes == expected);
    assert(bankHash(bus) == (paint < 2 ? UINT64_C(0x5B02791DC0A03028) : UINT64_C(0x413B5F2F19E0E27F)));
    for (const auto& write : bus.writes)
      if (write.command == 0x50) assert(write.bytes == std::vector<uint8_t>{0xD7});
    assert(has(bus, 0x04) && has(bus, 0x12) && has(bus, 0x02));
    assert(!has(bus, 0x00) && !has(bus, 0xE0) && !has(bus, 0xE5));
    assert(!bus.transaction && !bus.isBusy());
  }

  // Deferred paths must keep the X3 contract and never allocate an async shadow.
  for (bool compatibility : {false, true}) {
    bus.clear();
    if (compatibility)
      display.triggerDisplayAsync(FreeInkDisplay::FAST_REFRESH, false);
    else
      display.displayBufferAsync(FreeInkDisplay::FAST_REFRESH);
    assert(display._asyncShadow == nullptr);
    display.completeDisplay();
    display.finishDisplayAsync();
    assert(last(bus, 0x10).bytes == expected && has(bus, 0x02));
  }

#if FREEINK_SILKSCREEN_UC8279_AA
  testSilkscreen450Grayscale(display);
#else
  bus.clear();
  assert(!display.displayGrayscaleBase(GrayscaleMode::Absolute, FreeInkDisplay::FAST_REFRESH, false));
  assert(bus.writes.empty());
  display.displayGrayscaleBase(FreeInkDisplay::FAST_REFRESH, false);
  assert(last(bus, 0x20).bytes.size() == 42 && !has(bus, 0xE0) && !has(bus, 0xE5));
  bus.clear();
  display._driver->copyGrayscaleLsb(bus, expected.data());
  display._driver->copyGrayscaleMsb(bus, expected.data());
  assert(bus.writes.empty());
  display._driver->displayGray(bus, expected.data(), false, nullptr, true);
  assert(last(bus, 0x20).bytes.size() == 42 && !has(bus, 0xE0) && !has(bus, 0xE5));
#endif

  display._driver->deepSleep(bus);
  assert(last(bus, 0x07).bytes == std::vector<uint8_t>{0xA5});
  display._driver->begin(bus);
  display.skipInitialResync();  // HalDisplay::begin(true) on Quick Resume or silent reboot.
  for (int paint = 0; paint < 2; ++paint) {
    bus.clear();
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH, false);
    assert(bankHash(bus) == UINT64_C(0x5B02791DC0A03028));
    if (paint == 0) {
      const auto seed =
          std::find_if(bus.writes.begin(), bus.writes.end(), [](const auto& w) { return w.command == 0x10; });
      assert(seed != bus.writes.end() && seed->bytes == std::vector<uint8_t>(48000, 0xFF));
    }
  }

  // PON, DRF, POF timeouts and missing refresh assertion latch the test off.
  for (uint8_t fault : {0x04, 0x12, 0x02, 0xFF}) {
    bus.holdBusyAfter = 0xFF;
    bus.assertBusyOnRefresh = true;
    display._driver->begin(bus);
    bus.clear();
    bus.holdBusyAfter = fault;
    if (fault == 0xFF) {
      bus.assertBusyOnRefresh = false;
      busyLevel = HIGH;
    }
    display.displayBuffer(FreeInkDisplay::FULL_REFRESH, false);
    assert(has(bus, 0x07) && last(bus, 0x07).bytes == std::vector<uint8_t>{0xA5});
    if (fault == 0x12 || fault == 0xFF) {
      // No OLD-plane sync is written after a failed waveform.
      assert(std::count_if(bus.writes.begin(), bus.writes.end(), [](const auto& w) { return w.command == 0x10; }) == 1);
    }
    bus.clear();
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH, false);
    assert(bus.writes.empty());
    busyLevel = LOW;
  }
  bus.holdBusyAfter = 0xFF;
  bus.assertBusyOnRefresh = true;
  display._driver->begin(bus);
  bus.clear();
  display.displayBuffer(FreeInkDisplay::FAST_REFRESH, false);
  assert(has(bus, 0x12) && has(bus, 0x02) && !has(bus, 0x07));
#if FREEINK_SILKSCREEN_426
  BoardConfig::ACTIVE.displayController = BoardConfig::DisplayController::SSD1677;
  display.begin();
  assert(std::strcmp(display.getControllerName(), "SSD1677") == 0);
  assert(display._panelSel == FreeInkDisplay::PanelSel::X4);
  assert(display._driver->spiHz() == 20000000);
  assert(display.getBufferSize() == 48000);
#endif
  std::puts("PASS: manufacturer UC8279 800x480 init/window, GC/DU, planes, async lifetime, sleep and fault latch");
}
