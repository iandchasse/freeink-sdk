#pragma once

#include "src/lut/Uc8279X3Luts.h"

void checkGrayRecipe(const freeink::EpdBus& bus) {
  for (const auto& write : bus.writes) {
    if (write.command == 0x50) assert(write.bytes == std::vector<uint8_t>{0xD7});
    // The borrowed waveforms must not replace manufacturer analog/scan settings.
    for (uint8_t command : {0x00, 0x01, 0x03, 0x06, 0x30, 0x61, 0x65, 0x82, 0xE1}) assert(write.command != command);
  }
  assert(!bus.transaction && !bus.isBusy());
}

void checkRawBank(const freeink::EpdBus& bus, const uint8_t (*bank)[49], bool absolute) {
  const uint8_t overlayRegisters[] = {0x20, 0x23, 0x22, 0x21, 0x24};
  const uint8_t absoluteRegisters[] = {0x20, 0x24, 0x22, 0x23, 0x21};
  for (unsigned row = 0; row < 5; ++row)
    assert(last(bus, absolute ? absoluteRegisters[row] : overlayRegisters[row]).bytes ==
           std::vector<uint8_t>(bank[row], bank[row] + 49));
}

void testSilkscreen450Grayscale(freeink::FreeInkDisplay& display) {
  using namespace freeink;
  auto& bus = display._bus;
  auto& driver = *display._driver;
  const auto* bw = display.getFrameBuffer();
  std::vector<uint8_t> lsb(48000, 0xAA), msb(48000, 0xCC);
  auto ready = [&] {
    bus.holdBusyAfter = 0xFF;
    bus.assertBusyOnRefresh = true;
    busyLevel = LOW;
    driver.begin(bus);
    driver.display(bus, bw, nullptr, RefreshMode::Fast, false);
    driver.display(bus, bw, nullptr, RefreshMode::Fast, false);
    bus.clear();
  };
  auto stopped = [&] {
    assert(has(bus, 0x07) && last(bus, 0x07).bytes == std::vector<uint8_t>{0xA5});
    bus.clear();
    driver.beginGrayscale(bus, bw, GrayscaleMode::Direct, RefreshMode::Fast, false);
    driver.displayGrayscaleBase(bus, bw, RefreshMode::Fast, false);
    driver.preconditionGrayscale(bus, 0, 0, 800, 480);
    driver.copyGrayscaleLsb(bus, lsb.data());
    driver.copyGrayscaleMsb(bus, msb.data());
    driver.writeGrayscalePlaneStrip(bus, GrayPlane::Lsb, lsb.data(), 0, 1);
    driver.displayGray(bus, bw, false, nullptr, false);
    driver.cleanupGrayscaleBuffers(bus, bw);
    driver.grayscaleRevert(bus, bw);
    driver.display(bus, bw, nullptr, RefreshMode::Fast, false);
    assert(bus.writes.empty());
  };

  ready();
  assert(display.grayscaleCapabilities().stripUploads && !display.grayscaleCapabilities().asyncBase);
  assert(display.displayGrayscaleBase(GrayscaleMode::Overlay, FreeInkDisplay::FAST_REFRESH, false));
  assert(last(bus, 0xE0).bytes == std::vector<uint8_t>{0x02});
  assert(last(bus, 0xE5).bytes == std::vector<uint8_t>{0x5A});
  for (unsigned row = 0; row < 5; ++row)
    assert(last(bus, 0x20 + row).bytes ==
           std::vector<uint8_t>(kUc8279X3_XtfPreBwMid[row] + 1, kUc8279X3_XtfPreBwMid[row] + 43));
  assert(has(bus, 0x02));  // Each experimental waveform powers off, including conditioning.
  checkGrayRecipe(bus);
  bus.clear();
  display.copyGrayscaleBuffers(lsb.data(), msb.data());
  assert(last(bus, 0x10).bytes == lsb && last(bus, 0x13).bytes == msb);
  display.displayGrayBuffer();
  checkRawBank(bus, kUc8279X3_XtfAa, false);
  assert(last(bus, 0x90).bytes == (std::vector<uint8_t>{0, 0, 3, 0x1F, 0, 0, 1, 0xDF, 1}));
  assert(has(bus, 0x04) && has(bus, 0x12) && has(bus, 0x02));
  checkGrayRecipe(bus);
  driver.cleanupGrayscaleBuffers(bus, bw);

  // Strip coordinates use 480 gates, 100-byte rows and the tested bottom-first scan.
  for (uint16_t y : {uint16_t(0), uint16_t(100), uint16_t(477)}) {
    std::vector<uint8_t> strip(300);
    for (unsigned row = 0; row < 3; ++row)
      std::fill_n(strip.begin() + row * 100, 100, static_cast<uint8_t>(0x11 * (row + 1)));
    for (auto plane : {GrayPlane::Lsb, GrayPlane::Msb}) {
      bus.clear();
      driver.writeGrayscalePlaneStrip(bus, plane, strip.data(), y, 3);
      const uint16_t start = 477 - y, end = 479 - y;
      assert(last(bus, 0x90).bytes == (std::vector<uint8_t>{0, 0, 3, 0x1F, uint8_t(start >> 8), uint8_t(start),
                                                            uint8_t(end >> 8), uint8_t(end), 1}));
      std::reverse(strip.begin(), strip.end());
      const auto& write = last(bus, plane == GrayPlane::Lsb ? 0x10 : 0x13);
      assert(write.bytes == strip && write.transactions == 1);
      std::reverse(strip.begin(), strip.end());
      assert(bus.writes.back().command == 0x92 && !bus.transaction);
    }
    bus.clear();
    driver.writeGrayscalePlaneStrip(bus, GrayPlane::Lsb, strip.data(), 480, 1);
    driver.writeGrayscalePlaneStrip(bus, GrayPlane::Lsb, strip.data(), 479, 2);
    assert(bus.writes.empty());
  }

  // Both absolute entry points use unchanged XTH4 planes; the next B/W paint rebases.
  for (auto mode : {GrayscaleMode::Absolute, GrayscaleMode::Direct}) {
    ready();
    assert(display.displayGrayscaleBase(mode, FreeInkDisplay::FAST_REFRESH, false));
    display.copyGrayscaleBuffers(lsb.data(), msb.data());
    display.displayGrayBuffer();
    checkRawBank(bus, kUc8279X3_Xth4, true);
    checkGrayRecipe(bus);
    bus.clear();
    driver.cleanupGrayscaleBuffers(bus, bw);
    display.displayBuffer(FreeInkDisplay::FAST_REFRESH, false);
    assert(bankHash(bus) == UINT64_C(0x5B02791DC0A03028));
    assert(last(bus, 0x10).bytes.size() == 48000 && last(bus, 0x13).bytes.size() == 48000);
  }

  // Gray PON/DRF/POF timeout or missing BUSY assertion blocks every later entry.
  for (uint8_t fault : {0x04, 0x12, 0x02, 0xFF}) {
    ready();
    driver.copyGrayscaleLsb(bus, lsb.data());
    driver.copyGrayscaleMsb(bus, msb.data());
    bus.clear();
    bus.holdBusyAfter = fault;
    if (fault == 0xFF) {
      bus.assertBusyOnRefresh = false;
      busyLevel = HIGH;
    }
    driver.displayGray(bus, bw, false, nullptr, false);
    stopped();
  }
  // A failed base conditioning pass must not synchronize OLD or continue to upload.
  ready();
  bus.holdBusyAfter = 0x12;
  driver.displayGrayscaleBase(bus, bw, RefreshMode::Fast, false);
  assert(!has(bus, 0x10));
  stopped();

  // The destination transition after a Direct image uses the same fault latch.
  ready();
  driver.beginGrayscale(bus, bw, GrayscaleMode::Direct, RefreshMode::Fast, false);
  driver.copyGrayscaleLsb(bus, lsb.data());
  driver.copyGrayscaleMsb(bus, msb.data());
  driver.displayGray(bus, bw, false, nullptr, true);
  driver.cleanupGrayscaleBuffers(bus, bw);
  bus.clear();
  bus.holdBusyAfter = 0x12;
  driver.display(bus, bw, nullptr, RefreshMode::Fast, false);
  stopped();
  ready();
  std::puts(
      "PASS: 4.5-inch UC8279 conditioning/AA/XTH4, aligned planes/strips, retained analog recipe and gray fault latch");
}
