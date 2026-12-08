#pragma once

// FreeInk SDK — board hardware profiles + build composition.
//
// A BoardProfile describes a device's pinout, screen, and capabilities. The
// runtime-active profile is BoardConfig::ACTIVE; drivers (display / input /
// power) read from it so the same code adapts to any board.
//
// A build is composed along two axes:
//   * DEVICES   (-DFREEINK_DEVICE_<NAME>) — which hardware the binary supports.
//   * CAPABILITIES (-DFREEINK_CAP_<NAME>) — which feature code is compiled in.
//
// Devices that share a binary must share an MCU and (to be runtime-selected)
// supply their own detection in the consumer. X3 and X4 are two profiles in one
// ESP32-C3 binary, picked at runtime via EInkDisplay::setDisplayX3() (which calls
// selectDevice); ACTIVE defaults to a compile-time default until then.

#include <Arduino.h>
#include <initializer_list>
#include <driver/gpio.h>  // gpio_hold_dis in releaseSdRail()
#include <esp_rom_sys.h>  // esp_rom_printf in holdPowerRails()

// ============================================================================
// Build composition — devices x capabilities
// ============================================================================

// --- 1) Devices are selected explicitly --------------------------------------
// A build declares its hardware with one or more -DFREEINK_DEVICE_<NAME> in its
// platformio env (see platformio.sample.ini). There is no default and no
// inference from board macros — pick your device(s) by setting the flag(s). The
// coherence check below errors if none (or an incompatible mix) is selected.

// Normalize device flags to 0/1.
#ifndef FREEINK_DEVICE_X4
#define FREEINK_DEVICE_X4 0
#endif
#ifndef FREEINK_DEVICE_X3
#define FREEINK_DEVICE_X3 0
#endif
#ifndef FREEINK_DEVICE_X4PRO
#define FREEINK_DEVICE_X4PRO 0
#endif
#ifndef FREEINK_DEVICE_X4CLASSIC
#define FREEINK_DEVICE_X4CLASSIC 0
#endif
#ifndef FREEINK_DEVICE_M5
#define FREEINK_DEVICE_M5 0
#endif
#ifndef FREEINK_DEVICE_MURPHY
#define FREEINK_DEVICE_MURPHY 0
#endif
#ifndef FREEINK_DEVICE_DELINK
#define FREEINK_DEVICE_DELINK 0
#endif
#ifndef FREEINK_DEVICE_LILYGO
#define FREEINK_DEVICE_LILYGO 0
#endif
#ifndef FREEINK_DEVICE_M5PAPER
#define FREEINK_DEVICE_M5PAPER 0
#endif
#ifndef FREEINK_DEVICE_STICKY
#define FREEINK_DEVICE_STICKY 0
#endif
#ifndef FREEINK_DEVICE_PAPERMONO
#define FREEINK_DEVICE_PAPERMONO 0
#endif
#ifndef FREEINK_DEVICE_PAPERS3
#define FREEINK_DEVICE_PAPERS3 0
#endif
#ifndef FREEINK_DEVICE_MURPHY_M4
#define FREEINK_DEVICE_MURPHY_M4 0
#endif
// Experimental four-level gray on the Murphy M3 panel. See Uc8253MurphyDriver.h.
#ifndef FREEINK_MURPHY_GRAY
#define FREEINK_MURPHY_GRAY 0
#endif
#ifndef FREEINK_DEVICE_EEGO_A4
#define FREEINK_DEVICE_EEGO_A4 0
#endif
#ifndef FREEINK_DEVICE_ONEPAGE
#define FREEINK_DEVICE_ONEPAGE 0
#endif
#ifndef FREEINK_DEVICE_WS397
#define FREEINK_DEVICE_WS397 0
#endif
#ifndef FREEINK_DEVICE_PICCO
#define FREEINK_DEVICE_PICCO 0
#endif
#ifndef FREEINK_DEVICE_SILKSCREEN
#define FREEINK_DEVICE_SILKSCREEN 0
#endif

// Silkscreen's panel variant. -DSILKSCREEN_PANEL_368=1 builds the board with the Xteink X3's 3.68" 792x528
// panel on J2 in place of the 4.26" 800x480 one: the newer X3 batch's UC8279d, the only controller this
// variant supports, through the SDK's UC8279d X3 driver, the derived SILKSCREEN_368 profile, and no touch at
// all. It is the same device (FREEINK_DEVICE_SILKSCREEN, Board::Silkscreen), so the battery log, the
// key-access rules, the front light and the power policy apply to it as they are. 0 (the default) is the
// 4.26" board, and then the macro changes nothing below. Read before the driver block, which it selects.
#ifndef SILKSCREEN_PANEL_368
#define SILKSCREEN_PANEL_368 0
#endif
static_assert(SILKSCREEN_PANEL_368 == 0 || SILKSCREEN_PANEL_368 == 1,
              "SILKSCREEN_PANEL_368 is 0 (the 4.26\" panel) or 1 (the Xteink X3's 3.68\" panel)");
static_assert(!SILKSCREEN_PANEL_368 || FREEINK_DEVICE_SILKSCREEN,
              "SILKSCREEN_PANEL_368 is a Silkscreen build option: it needs -DFREEINK_DEVICE_SILKSCREEN=1");
// This build is the Silkscreen 3.68" variant. The libraries key on this, not on the macro itself.
#define FREEINK_SILKSCREEN_368 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_368)

// Experimental GDEY075T7 on the same board and connector, with no touch tail.
#ifndef SILKSCREEN_PANEL_750
#define SILKSCREEN_PANEL_750 0
#endif
static_assert(SILKSCREEN_PANEL_750 == 0 || SILKSCREEN_PANEL_750 == 1, "SILKSCREEN_PANEL_750 must be 0 or 1");
static_assert(!SILKSCREEN_PANEL_750 || FREEINK_DEVICE_SILKSCREEN,
              "SILKSCREEN_PANEL_750 needs -DFREEINK_DEVICE_SILKSCREEN=1");
#define FREEINK_SILKSCREEN_750 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_750)
#define FREEINK_DRIVER_UC8179_750 FREEINK_SILKSCREEN_750

// Experimental GDEH0576T81 on J2.
#ifndef SILKSCREEN_PANEL_576
#define SILKSCREEN_PANEL_576 0
#endif
static_assert(SILKSCREEN_PANEL_576 == 0 || SILKSCREEN_PANEL_576 == 1, "SILKSCREEN_PANEL_576 must be 0 or 1");
static_assert(!SILKSCREEN_PANEL_576 || FREEINK_DEVICE_SILKSCREEN,
              "SILKSCREEN_PANEL_576 needs -DFREEINK_DEVICE_SILKSCREEN=1");
#define FREEINK_SILKSCREEN_576 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_576)

// Separate forced-controller tests for the 800x480 SE045ONQW24 sample.
#ifndef SILKSCREEN_PANEL_450_UC8179
#define SILKSCREEN_PANEL_450_UC8179 0
#endif
#ifndef SILKSCREEN_PANEL_450_SSD2677
#define SILKSCREEN_PANEL_450_SSD2677 0
#endif
#ifndef SILKSCREEN_PANEL_450_UC8279
#define SILKSCREEN_PANEL_450_UC8279 0
#endif
#ifndef SILKSCREEN_PANEL_450_UC8279_AA
#define SILKSCREEN_PANEL_450_UC8279_AA 0
#endif
static_assert(SILKSCREEN_PANEL_450_UC8279_AA == 0 || SILKSCREEN_PANEL_450_UC8279_AA == 1,
              "Silkscreen 4.5-inch UC8279 AA selector must be 0 or 1");
static_assert(!SILKSCREEN_PANEL_450_UC8279_AA || (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_450_UC8279),
              "Silkscreen 4.5-inch AA requires the external UC8279 profile");
static_assert((SILKSCREEN_PANEL_450_UC8179 == 0 || SILKSCREEN_PANEL_450_UC8179 == 1) &&
                  (SILKSCREEN_PANEL_450_SSD2677 == 0 || SILKSCREEN_PANEL_450_SSD2677 == 1) &&
                  (SILKSCREEN_PANEL_450_UC8279 == 0 || SILKSCREEN_PANEL_450_UC8279 == 1),
              "Silkscreen 4.5-inch selectors must be 0 or 1");
static_assert(!(SILKSCREEN_PANEL_450_UC8179 || SILKSCREEN_PANEL_450_SSD2677 || SILKSCREEN_PANEL_450_UC8279) ||
                  FREEINK_DEVICE_SILKSCREEN,
              "Silkscreen 4.5-inch selectors need FREEINK_DEVICE_SILKSCREEN=1");
static_assert(SILKSCREEN_PANEL_368 + SILKSCREEN_PANEL_750 + SILKSCREEN_PANEL_576 + SILKSCREEN_PANEL_450_UC8179 +
                      SILKSCREEN_PANEL_450_SSD2677 + SILKSCREEN_PANEL_450_UC8279 <=
                  1,
              "Select only one Silkscreen panel variant");
#define FREEINK_SILKSCREEN_450_UC8179 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_450_UC8179)
#define FREEINK_SILKSCREEN_450_SSD2677 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_450_SSD2677)
#define FREEINK_SILKSCREEN_450_UC8279 (FREEINK_DEVICE_SILKSCREEN && SILKSCREEN_PANEL_450_UC8279)
#define FREEINK_SILKSCREEN_450_UC8279_AA (FREEINK_SILKSCREEN_450_UC8279 && SILKSCREEN_PANEL_450_UC8279_AA)
#define FREEINK_SILKSCREEN_450 \
  (FREEINK_SILKSCREEN_450_UC8179 || FREEINK_SILKSCREEN_450_SSD2677 || FREEINK_SILKSCREEN_450_UC8279)
#define FREEINK_SILKSCREEN_SSD2677_MONO (FREEINK_SILKSCREEN_576 || FREEINK_SILKSCREEN_450_SSD2677)
#define FREEINK_SILKSCREEN_FRONT_KEYS_ONLY (FREEINK_SILKSCREEN_750 || FREEINK_SILKSCREEN_576)
#define FREEINK_SILKSCREEN_426                                                                             \
  (FREEINK_DEVICE_SILKSCREEN && !SILKSCREEN_PANEL_368 && !SILKSCREEN_PANEL_750 && !SILKSCREEN_PANEL_576 && \
   !FREEINK_SILKSCREEN_450)
#define FREEINK_SILKSCREEN_426_OR_450 (FREEINK_SILKSCREEN_426 || FREEINK_SILKSCREEN_450)
#define FREEINK_SILKSCREEN_UC8279_800 (FREEINK_SILKSCREEN_426 || FREEINK_SILKSCREEN_450_UC8279)
#define FREEINK_SILKSCREEN_UC8279_AA (FREEINK_SILKSCREEN_426 || FREEINK_SILKSCREEN_450_UC8279_AA)

#ifndef FREEINK_DEVICE_METALIO_EINK4
#define FREEINK_DEVICE_METALIO_EINK4 0
#endif
#if FREEINK_DEVICE_METALIO_EINK4
#include "MetalioEInk4Board.h"
#endif
#ifndef FREEINK_DEVICE_E1001
#define FREEINK_DEVICE_E1001 0
#endif

// --- 2) Coherence: exactly one MCU family, at least one device ---------------
#define FREEINK_DEVICE_COUNT                                                                                    \
  (!!FREEINK_DEVICE_X4 + !!FREEINK_DEVICE_X3 + !!FREEINK_DEVICE_X4PRO + !!FREEINK_DEVICE_X4CLASSIC +            \
   !!FREEINK_DEVICE_M5 + !!FREEINK_DEVICE_MURPHY + !!FREEINK_DEVICE_DELINK + !!FREEINK_DEVICE_LILYGO +          \
   !!FREEINK_DEVICE_M5PAPER + !!FREEINK_DEVICE_STICKY + !!FREEINK_DEVICE_PAPERMONO + !!FREEINK_DEVICE_PAPERS3 + \
   !!FREEINK_DEVICE_MURPHY_M4 + !!FREEINK_DEVICE_EEGO_A4 + !!FREEINK_DEVICE_ONEPAGE + !!FREEINK_DEVICE_WS397 +  \
   !!FREEINK_DEVICE_METALIO_EINK4 + !!FREEINK_DEVICE_PICCO + !!FREEINK_DEVICE_SILKSCREEN + !!FREEINK_DEVICE_E1001)
#if FREEINK_DEVICE_COUNT == 0
#error \
    "FreeInk: no device selected. Pass at least one -DFREEINK_DEVICE_<NAME> (X4, X3, X4PRO, X4CLASSIC, M5, MURPHY, DELINK, LILYGO, M5PAPER, STICKY, PAPERMONO, PAPERS3, MURPHY_M4, EEGO_A4, ONEPAGE, WS397, METALIO_EINK4, PICCO, SILKSCREEN, E1001) in your build env — see platformio.sample.ini."
#endif
// Each device belongs to one MCU family; a binary targets exactly one. X3/X4 are
// ESP32-C3; M5 PaperColor/Murphy/de-link/LilyGo are ESP32-S3; M5Paper v1.1 is the
// classic ESP32 (ESP32-D0WDQ6); OnePage is ESP32-C61. The families differ in
// deep-sleep wakeup, SPI peripheral count, and toolchain, so they never share a binary.
#define FREEINK_MCU_C3 (FREEINK_DEVICE_X3 || FREEINK_DEVICE_X4)
#define FREEINK_MCU_C61 (FREEINK_DEVICE_ONEPAGE)
#define FREEINK_MCU_S3                                                                                    \
  (FREEINK_DEVICE_M5 || FREEINK_DEVICE_MURPHY || FREEINK_DEVICE_DELINK || FREEINK_DEVICE_LILYGO ||        \
   FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_X4CLASSIC || FREEINK_DEVICE_PAPERMONO ||  \
   FREEINK_DEVICE_PAPERS3 || FREEINK_DEVICE_MURPHY_M4 || FREEINK_DEVICE_EEGO_A4 || FREEINK_DEVICE_WS397 || \
   FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || FREEINK_DEVICE_SILKSCREEN || FREEINK_DEVICE_E1001)
#define FREEINK_MCU_ESP32 (FREEINK_DEVICE_M5PAPER)
#if (FREEINK_MCU_C3 + FREEINK_MCU_C61 + FREEINK_MCU_S3 + FREEINK_MCU_ESP32) != 1
#error \
    "FreeInk: all selected devices must share one MCU family — ESP32-C3 (X3/X4), ESP32-C61 (OnePage), ESP32-S3 (M5/Murphy/de-link/LilyGo/Sticky/X4Pro), or ESP32 (M5Paper). Build one binary per family."
#endif

// --- 3) Derive panel drivers from the device set -----------------------------
// Sticky reuses SSD1677: its 800x480 panel rides a 24-pin FPC whose GDR/RESE/BS1
// + dual VSH1/VSH2 + external VGH/VGL/VSL/VCOM charge pump is the SSD1677
// application circuit (same controller + resolution as X4 / de-link / OnePage).
// X4 Pro is a distinct ESP32-S3 device (NOT the C3 X4): its 800x480 panel may
// use SSD1677, UC8179, or UC8279, recovered from OEM firmware and hardware
// references — see docs/xteink-x4pro-support.md.
// Silkscreen's 4.26" board takes the SSD1677; its 3.68" variant (SILKSCREEN_PANEL_368)
// carries the X3's UC8279d panel and links that driver below instead.
#if FREEINK_DEVICE_X4 || FREEINK_DEVICE_DELINK || FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4PRO || \
    FREEINK_DEVICE_X4CLASSIC || FREEINK_DEVICE_MURPHY_M4 || FREEINK_DEVICE_ONEPAGE || FREEINK_DEVICE_WS397 || \
    FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || FREEINK_SILKSCREEN_426
#define FREEINK_DRIVER_SSD1677 1
#else
#define FREEINK_DRIVER_SSD1677 0
#endif
#if FREEINK_DEVICE_X3
#define FREEINK_DRIVER_UC8253_X3 1
#else
#define FREEINK_DRIVER_UC8253_X3 0
#endif
// UltraChip controller variants. Newer batches of several Xteink panels ship an
// UltraChip controller in place of the original. Both are in the UC81xx KW
// command family but are separate drivers (different power/LUT bring-up):
//   * UC8279d — X3 (792x528), replaces the UC8253. Uses external waveforms.
//   * UC8179  — X4 / X4 Pro (800x480), replaces the SSD1677. Needs an explicit
//     PLL/booster/VCOM bring-up.
//   * UC8279 (800x480) — a second UltraChip variant of the X4 Pro panel
//     (LUT_VER 0x02/0x68); its own driver (different PSR/PLL init, 1-byte CDI,
//     gate offset, inverted AA planes).
//   * Silkscreen UC8279 (800x480) — manufacturer initialization and B/W banks,
//     zero-origin window and X3 gray banks, on the UC8279d driver.
// Which controller a given unit runs is resolved at boot by the display-bus
// probe (0x70 VER readback; NVS hw_calib/screenType is diagnostics-only) and the
// matching driver is selected before display begin(). Link each driver wherever
// a batch might carry it. The Silkscreen 3.68" variant carries the X3's UC8279d
// panel and nothing else (its controller is fixed in its profile and never
// probed), so it links that driver alone: not the UC8253, the SSD1677 or the
// UC8279 X4 driver.
#if FREEINK_DEVICE_X3 || FREEINK_SILKSCREEN_368 || FREEINK_SILKSCREEN_UC8279_800
#define FREEINK_DRIVER_UC8279 1
#else
#define FREEINK_DRIVER_UC8279 0
#endif
#if FREEINK_DEVICE_X4 || FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_X4CLASSIC || FREEINK_SILKSCREEN_450_UC8179
#define FREEINK_DRIVER_UC8179 1
#else
#define FREEINK_DRIVER_UC8179 0
#endif
#if FREEINK_DEVICE_X4 || FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_X4CLASSIC
#define FREEINK_DRIVER_UC8279_X4 1
#else
#define FREEINK_DRIVER_UC8279_X4 0
#endif
// M5 PaperColor has two interchangeable display backends: the fast hand-rolled
// ED2208 driver (default), or M5's official M5GFX/M5Unified path (opt in with
// -DFREEINK_M5_OFFICIAL=1, which pulls the M5 libraries — see platformio.sample).
#if FREEINK_DEVICE_M5 && defined(FREEINK_M5_OFFICIAL) && FREEINK_M5_OFFICIAL
#define FREEINK_DRIVER_M5_OFFICIAL 1
#define FREEINK_DRIVER_ED2208 0
#elif FREEINK_DEVICE_M5
#define FREEINK_DRIVER_ED2208 1
#define FREEINK_DRIVER_M5_OFFICIAL 0
#else
#define FREEINK_DRIVER_ED2208 0
#define FREEINK_DRIVER_M5_OFFICIAL 0
#endif
#if FREEINK_DEVICE_MURPHY
#define FREEINK_DRIVER_UC8253_MURPHY 1
#else
#define FREEINK_DRIVER_UC8253_MURPHY 0
#endif
// LilyGo T5 S3 and M5Stack PaperS3: raw-parallel ED047TC1 via LovyanGFX (M5GFX).
// External-bus driver; each board injects its own bus pins/power in an
// LgfxEpdConfig (PaperS3's rails are plain GPIOs, LilyGo's ride a PMIC+expander).
#if FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_PAPERS3
#define FREEINK_DRIVER_LGFX_EPD 1
#else
#define FREEINK_DRIVER_LGFX_EPD 0
#endif
// M5Paper v1.1: ED047TC1 behind an IT8951E timing controller (its own framebuffer
// SRAM, 16-bit-word SPI with MISO reads). The driver owns its SPI end to end.
#if FREEINK_DEVICE_M5PAPER
#define FREEINK_DRIVER_IT8951 1
#else
#define FREEINK_DRIVER_IT8951 0
#endif
#if FREEINK_DEVICE_PAPERMONO
#define FREEINK_DRIVER_PAPER_MONO 1
#else
#define FREEINK_DRIVER_PAPER_MONO 0
#endif
// EEGO Reader A4: UC8279C (768x552), UC81xx KW-family sibling of the UC8279 X4 driver.
// Seeed reTerminal E1001: 7.5" 800x480 UC8179, own compact driver (not the X4-family one).
#if FREEINK_DEVICE_E1001
#define FREEINK_DRIVER_UC8179_E1001 1
#else
#define FREEINK_DRIVER_UC8179_E1001 0
#endif
#if FREEINK_DEVICE_EEGO_A4
#define FREEINK_DRIVER_UC8279C 1
#else
#define FREEINK_DRIVER_UC8279C 0
#endif

// --- 4) Derive default capabilities (override with -DFREEINK_CAP_*=0/1) -------
// Every device whose profile has a touch controller. Adding a touch device or
// controller: follow the checklist in docs/adding-a-touch-controller.md.
#define FREEINK_TOUCH_DEVICE_SELECTED                                                                   \
  (FREEINK_DEVICE_MURPHY || FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_M5PAPER || FREEINK_DEVICE_STICKY || \
   FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_PAPERS3 || FREEINK_DEVICE_MURPHY_M4 || \
   FREEINK_DEVICE_EEGO_A4 || FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || FREEINK_SILKSCREEN_426_OR_450)
#ifndef FREEINK_CAP_TOUCH
#define FREEINK_CAP_TOUCH FREEINK_TOUCH_DEVICE_SELECTED
#endif
// Touch-controller drivers, one flag per BoardConfig::TouchController. InputManager
// dispatches on ACTIVE.touch.controller at runtime and selectDevice() can switch
// ACTIVE, so without these a touch build carries every driver. Each flag is 1 when
// a selected device's profile names that controller; a multi-device binary gets
// the union over its devices. Override any with -DFREEINK_TOUCH_<CONTROLLER>=0/1:
// switching off a driver a selected profile needs fails the static_asserts after
// DEFAULT_DEVICE, so it is a build error rather than a touchscreen that never
// answers. A touch build whose selected profiles name no controller (CAP_TOUCH
// forced on for touchless devices, or a device not classified here yet) keeps
// every driver, as before; -DFREEINK_TOUCH_ALL_DRIVERS=1 forces that anywhere.
#ifndef FREEINK_TOUCH_ALL_DRIVERS
#define FREEINK_TOUCH_ALL_DRIVERS (!FREEINK_TOUCH_DEVICE_SELECTED)
#endif
#ifndef FREEINK_TOUCH_CHSC6X  // Murphy M3
#define FREEINK_TOUCH_CHSC6X (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_MURPHY))
#endif
#ifndef FREEINK_TOUCH_GT911  // LilyGo T5 S3, M5Paper v1.1, PaperS3, Sticky, X4 Pro; Silkscreen alternate jumpers
#define FREEINK_TOUCH_GT911                                                                                   \
  (FREEINK_CAP_TOUCH &&                                                                                       \
   (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_M5PAPER || FREEINK_DEVICE_PAPERS3 || \
    FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4PRO || (FREEINK_SILKSCREEN_426_OR_450 && SILKSCREEN_TOUCH_ALT_JUMPERS)))
#endif
#ifndef FREEINK_TOUCH_FT5X06  // Paper Mono and Silkscreen (FT6336 on the FT5x06 register set)
#define FREEINK_TOUCH_FT5X06 \
  (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_PAPERMONO || FREEINK_SILKSCREEN_426_OR_450))
#endif
#ifndef FREEINK_TOUCH_FT6336U  // Murphy M4
#define FREEINK_TOUCH_FT6336U (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_MURPHY_M4))
#endif
#ifndef FREEINK_TOUCH_GSLX680  // EEGO A4
#define FREEINK_TOUCH_GSLX680 (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_EEGO_A4))
#endif
#ifndef FREEINK_TOUCH_CST816S  // Metalio E-Ink 4
#define FREEINK_TOUCH_CST816S (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_METALIO_EINK4))
#endif
#ifndef FREEINK_TOUCH_TMA525C  // Onyx Picco
#define FREEINK_TOUCH_TMA525C (FREEINK_CAP_TOUCH && (FREEINK_TOUCH_ALL_DRIVERS || FREEINK_DEVICE_PICCO))
#endif
// GT911 INT as a light-sleep wake source (InputManager::touchWakeIrqPin). OPT-IN
// (default off), not board-derived. Inert unless FREEINK_TOUCH_GT911 is also set:
// a build without the GT911 driver compiles none of it and the accessor reports -1.
#ifndef FREEINK_GT911_INT_WAKE
#define FREEINK_GT911_INT_WAKE 0
#endif
#ifndef FREEINK_CAP_FRONTLIGHT
// EEGO A4's frontlight is an I2C LED driver (viaI2cLed), not LEDC PWM — the
// FrontlightManager I2C backend drives it.
#define FREEINK_CAP_FRONTLIGHT                                                                        \
  (FREEINK_DEVICE_DELINK || FREEINK_DEVICE_MURPHY || FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_X4PRO || \
   FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_MURPHY_M4 || FREEINK_DEVICE_EEGO_A4 || FREEINK_DEVICE_PICCO)
#endif
// Warm/cool color-temperature frontlight: a second warm PWM channel on top of
// the brightness one (FrontlightConfig::gpioWarm). Sub-capability of
// FREEINK_CAP_FRONTLIGHT — gates the warmth UI/settings out of single-channel
// builds (Paper Mono, de-link, Murphy, LilyGo). Within a multi-device build
// the profile's gpioWarm stays the runtime truth (hasColorTemperature()).
#ifndef FREEINK_CAP_WARMLIGHT
#define FREEINK_CAP_WARMLIGHT \
  (FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_MURPHY_M4 || FREEINK_DEVICE_EEGO_A4 || FREEINK_DEVICE_PICCO)
#endif
// USB Mass Storage ("USB Transfer" mode): exposes the SD card to a host over
// USB-MSC. OPT-IN (default off), NOT board-derived, so a board enables it in
// its OWN env (e.g. -DFREEINK_CAP_USB_MSC=1). Native-USB (ESP32-S3/C3 OTG)
// targets only. When 0, UsbMassStorage links stub bodies and pulls in no
// TinyUSB/MSC code.
//
// ARDUINO_USB_MODE=0 is one way to reach the OTG PHY, not a requirement of this
// library. A firmware can equally keep ARDUINO_USB_MODE=1 — so USB Serial/JTAG
// stays the board's normal USB personality for monitoring and flashing — and
// switch the shared PHY to OTG at runtime for the duration of a transfer,
// handing it back before it reboots out of the mode. X4 Pro and LilyGo T5 S3
// both ship that way in CrossPoint.
//
// What this DOES require is the platform's prebuilt Arduino core, whose TinyUSB
// component is built with CONFIG_TINYUSB_MSC_ENABLED: an env that rebuilds the
// core from source (custom_sdkconfig / custom_component_remove) drops that
// component and USBMSC will not link.
//
// Storage must expose a 512-byte-sector block device. Both SDCardManager
// backends do — SDMMC natively, and SPI through SdFat's own SdCard — so this is
// no longer an SDMMC-only capability.
#ifndef FREEINK_CAP_USB_MSC
#define FREEINK_CAP_USB_MSC 0
#endif
// BLE HID host. The BleKeyboardHost lib pairs/connects to Bluetooth Low Energy
// HID peripherals such as keyboards and page turners and emits translated key
// events; it compiles its NimBLE central code only when this is set, otherwise
// it links stub bodies and pulls in no BLE code at all. Default off: it's an
// opt-in feature, not board-derived. ESP32-C3/S3 targets only (BLE required).
#ifndef FREEINK_CAP_BLE_HID_HOST
#ifdef FREEINK_CAP_BLE_KEYBOARD
#define FREEINK_CAP_BLE_HID_HOST FREEINK_CAP_BLE_KEYBOARD
#else
#define FREEINK_CAP_BLE_HID_HOST 0
#endif
#endif
#ifndef FREEINK_CAP_BLE_KEYBOARD
#define FREEINK_CAP_BLE_KEYBOARD FREEINK_CAP_BLE_HID_HOST
#endif
// Scan-list policy for the BLE HID host. Default hides anonymous non-HID
// advertisers so firmware pairing UIs are not filled with random beacon
// addresses. Set -DFREEINK_BLE_HID_SHOW_UNNAMED_DEVICES=1 during bring-up to
// include connectable unnamed devices as probe candidates. Devices advertising
// HID are always kept, even without a name.
#ifndef FREEINK_BLE_HID_SHOW_UNNAMED_DEVICES
#define FREEINK_BLE_HID_SHOW_UNNAMED_DEVICES 0
#endif
// Security policy for BLE HID host pairing. Default to Just Works bonding
// because many page-turner remotes have no input/display capability and reject
// mandatory MITM/passkey pairing. Firmware that specifically wants keyboard
// passkey pairing can opt in with -DFREEINK_BLE_HID_REQUIRE_MITM=1.
#ifndef FREEINK_BLE_HID_REQUIRE_MITM
#define FREEINK_BLE_HID_REQUIRE_MITM 0
#endif

// I2C fuel-gauge battery backend. Compiled in when a build contains a gauge
// device (X3's BQ27220, or LilyGo's BQ27220+BQ25896). Selection is then *runtime*
// per active profile (BatteryMonitor uses the gauge only when
// ACTIVE.batteryGauge.gaugeAddr != 0) — required because X3 (gauge) and X4 (ADC)
// share one C3 binary.
#ifndef FREEINK_BATTERY_I2C_GAUGE
#define FREEINK_BATTERY_I2C_GAUGE                                                            \
  (FREEINK_DEVICE_X3 || FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4PRO || \
   FREEINK_DEVICE_X4CLASSIC || FREEINK_DEVICE_WS397 || FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || \
   FREEINK_DEVICE_EEGO_A4)
#endif
#ifndef FREEINK_CAP_COLOR
#define FREEINK_CAP_COLOR (FREEINK_DEVICE_M5)
#endif
#ifndef FREEINK_CAP_AUDIO
#define FREEINK_CAP_AUDIO (FREEINK_DEVICE_MURPHY || FREEINK_DEVICE_M5 || FREEINK_DEVICE_METALIO_EINK4)
#endif
// Microphone capture (PDM or module I2S). Separate from FREEINK_CAP_AUDIO (output): the
// Sticky has a PDM mic but no output codec. The Microphone lib compiles its
// capture path only when this is set; otherwise it links stub bodies.
#ifndef FREEINK_CAP_MIC
#define FREEINK_CAP_MIC (FREEINK_DEVICE_STICKY || FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_METALIO_EINK4)
#endif
// On-board I2C sensors. Each lib (Rtc / EnvironmentSensor / Imu) compiles its
// I2C driver only when its flag is set; otherwise it links stub bodies.
#ifndef FREEINK_CAP_RTC
#define FREEINK_CAP_RTC                                                                             \
  (FREEINK_DEVICE_X3 || FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_X4CLASSIC || \
   FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_PAPERS3 || FREEINK_DEVICE_LILYGO || FREEINK_DEVICE_EEGO_A4 || \
   FREEINK_DEVICE_WS397 || FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || FREEINK_DEVICE_SILKSCREEN || FREEINK_DEVICE_E1001)
#endif
#ifndef FREEINK_CAP_TEMP_HUMIDITY
#define FREEINK_CAP_TEMP_HUMIDITY (FREEINK_DEVICE_STICKY)
#endif
#ifndef FREEINK_CAP_IMU
#define FREEINK_CAP_IMU \
  (FREEINK_DEVICE_X3 || FREEINK_DEVICE_STICKY || FREEINK_DEVICE_X4CLASSIC || FREEINK_DEVICE_WS397 || FREEINK_DEVICE_METALIO_EINK4 || \
   FREEINK_DEVICE_PICCO || FREEINK_DEVICE_PAPERMONO)
#endif
// Consumer-triggered vibration output; independent of audio and input events.
#ifndef FREEINK_CAP_HAPTIC
#define FREEINK_CAP_HAPTIC (FREEINK_DEVICE_METALIO_EINK4)
#endif
// LEDC PWM buzzer (tone beeper). The Buzzer lib drives the AudioConfig.buzzer
// pin; on for boards that wire one (Sticky GPIO48, Murphy GPIO46, PaperS3
// GPIO21). Separate from FREEINK_CAP_AUDIO — a buzzer is a tone device, not a
// WAV/codec output.
#ifndef FREEINK_CAP_BUZZER
#define FREEINK_CAP_BUZZER \
  (FREEINK_DEVICE_STICKY || FREEINK_DEVICE_MURPHY || FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_PAPERS3)
#endif
#ifndef FREEINK_CAP_LED
#define FREEINK_CAP_LED (FREEINK_DEVICE_M5 || FREEINK_DEVICE_PAPERMONO)
#endif
#ifndef FREEINK_CAP_NET_TLS13
#if defined(FREEINK_NET_WOLFSSL)
#define FREEINK_CAP_NET_TLS13 1
#else
#define FREEINK_CAP_NET_TLS13 0
#endif
#endif
// Profile-data mechanisms (see the "Optional profile fields" table in the README)
// that only the devices setting that data compile in. With a flag at 0 the
// matching accessor below folds to false/0, so the code and its statics drop out.
//   ADC_LADDERS:   InputStyle::AdcLadders key decoding (BoardProfile::adcLadders)
//   CHARGE_LADDER: the analog charge-status ladder (BoardProfile::chargeLadder)
//   POWER_POLICY:  the PowerConfig policy fields read through powerPolicy()
//   I2C_RECOVERY:  SensorsConfig::i2cBusRecovery (stuck-bus recovery, sleep release)
//   DISPLAY_PROBE_POLICY: BoardProfile::displayProbe and DisplayPins::busyPullUp
//                  (the display-controller probe policy, and the BUSY_N pull-up and
//                  driver-free deep sleep of an UltraChip panel the probe picked)
//   FRONTLIGHT_PROBE: FrontlightConfig::loadProbeWindowMs / railSafeV (the switch-on
//                  load probe, its record kept across deep sleep, and the wait for
//                  the LED rail before the colour select moves after a trip)
//   PROBE_IDENTITY: TouchConfig::requireFocalTechId and SensorsConfig::rtcIdentityCheck
//                  (a device at the touch or RTC address is identified before
//                  anything is written to it)
#ifndef FREEINK_CAP_ADC_LADDERS
#define FREEINK_CAP_ADC_LADDERS (FREEINK_DEVICE_SILKSCREEN)
#endif
#ifndef FREEINK_CAP_CHARGE_LADDER
#define FREEINK_CAP_CHARGE_LADDER (FREEINK_DEVICE_SILKSCREEN)
#endif
#ifndef FREEINK_CAP_POWER_POLICY
#define FREEINK_CAP_POWER_POLICY (FREEINK_DEVICE_SILKSCREEN)
#endif
#ifndef FREEINK_CAP_I2C_RECOVERY
#define FREEINK_CAP_I2C_RECOVERY (FREEINK_DEVICE_SILKSCREEN)
#endif
#ifndef FREEINK_CAP_DISPLAY_PROBE_POLICY
#define FREEINK_CAP_DISPLAY_PROBE_POLICY (FREEINK_DEVICE_SILKSCREEN)
#endif
#ifndef FREEINK_CAP_FRONTLIGHT_PROBE
#define FREEINK_CAP_FRONTLIGHT_PROBE (FREEINK_DEVICE_SILKSCREEN && FREEINK_CAP_FRONTLIGHT)
#endif
#if FREEINK_CAP_FRONTLIGHT_PROBE && !FREEINK_CAP_FRONTLIGHT
#error "FREEINK_CAP_FRONTLIGHT_PROBE needs FREEINK_CAP_FRONTLIGHT"
#endif
#ifndef FREEINK_CAP_PROBE_IDENTITY
#define FREEINK_CAP_PROBE_IDENTITY (FREEINK_DEVICE_SILKSCREEN)
#endif
// Bring-up diagnostics: the managers also record what they observe (BUSY waits
// and the refresh mode a driver ran, SD mount attempts, charge-ladder samples,
// front-light trips, raw touch coordinates, touch sleep results, this boot's
// reset records) and expose read accessors, for a hardware test build. Off by
// default, and then neither the records nor the accessors are compiled, so the
// managers build to the same object code as without this flag.
#ifndef FREEINK_DIAGNOSTICS
#define FREEINK_DIAGNOSTICS 0
#endif

// Place the facade framebuffer(s) in PSRAM (heap, MALLOC_CAP_SPIRAM) instead of
// internal DRAM on every build with PSRAM (BOARD_HAS_PSRAM). M5Paper v1.1, Paper
// Mono, Picco and Silkscreen 5.76 always have it. M5Paper's 63KB 540x960
// framebuffer exceeds the classic ESP32's free internal DRAM. Allocation falls
// back to internal DRAM when PSRAM is unavailable. Every bus reads the
// framebuffer with the CPU, so no transfer DMAs from PSRAM.
// (The prebuilt Arduino-ESP32 libs disable BSS-in-PSRAM, so this is a runtime
// heap allocation, not EXT_RAM_BSS_ATTR.)
#ifndef FREEINK_FB_PSRAM
#if defined(BOARD_HAS_PSRAM) || FREEINK_DEVICE_M5PAPER || FREEINK_DEVICE_PAPERMONO || FREEINK_DEVICE_PICCO || \
    FREEINK_SILKSCREEN_576
#define FREEINK_FB_PSRAM 1
#else
#define FREEINK_FB_PSRAM 0
#endif
#endif

// SD transport. de-link (4-bit) and X4 Pro (1-bit) are wired for SDMMC; SdFat
// can't drive SDIO, so they get a native esp-idf SDMMC block device behind
// SDCardManager. Every other board stays on SdFat-over-SPI. The consumer's build
// must define USE_BLOCK_DEVICE_INTERFACE=1 for the SdFat FsVolume these mount on.
// Override with -DFREEINK_SD_SDMMC=0/1.
#ifndef FREEINK_SD_SDMMC
#define FREEINK_SD_SDMMC                                                                            \
  (FREEINK_DEVICE_DELINK || FREEINK_DEVICE_X4PRO || FREEINK_DEVICE_X4CLASSIC || FREEINK_DEVICE_PAPERMONO || \
   FREEINK_DEVICE_MURPHY_M4 || FREEINK_DEVICE_WS397 || FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_PICCO || FREEINK_DEVICE_SILKSCREEN)
#endif

// Serial log transport hint for consumer firmware. Boards can share the same MCU
// but expose logs differently: LilyGo T5 S3 is monitored over native USB CDC,
// while Sticky bring-up is more reliable through the IDF/ROM console path.
#define FREEINK_LOG_TRANSPORT_SERIAL 0
#define FREEINK_LOG_TRANSPORT_USB_CDC_WRITE 1
#define FREEINK_LOG_TRANSPORT_ROM_PRINTF 2
#ifndef FREEINK_LOG_TRANSPORT
#if FREEINK_DEVICE_LILYGO
#define FREEINK_LOG_TRANSPORT FREEINK_LOG_TRANSPORT_USB_CDC_WRITE
#elif FREEINK_DEVICE_STICKY
#define FREEINK_LOG_TRANSPORT FREEINK_LOG_TRANSPORT_ROM_PRINTF
#else
#define FREEINK_LOG_TRANSPORT FREEINK_LOG_TRANSPORT_SERIAL
#endif
#endif

// Bidirectional serial transport exposed by the board's physical USB-C port.
// Most boards route it through Arduino's selected Serial implementation, while
// Sticky's on-board WCH bridge is wired to UART0 instead of native USB CDC.
#if FREEINK_DEVICE_STICKY
#define FREEINK_SERIAL_HAS_TX_TIMEOUT 0
#else
#define FREEINK_SERIAL_HAS_TX_TIMEOUT (ARDUINO_USB_CDC_ON_BOOT)
#endif

namespace BoardConfig {

#if FREEINK_DEVICE_STICKY
inline HardwareSerial& serialTransport() { return Serial0; }
#else
inline auto& serialTransport() { return Serial; }
#endif

// Physical device family. X3 and X4 are sibling devices on the same ESP32-C3
// board (identical pinout, different panel/size): both profiles compile into the
// C3 binary and one is chosen at runtime (setDisplayX3() -> selectDevice).
enum class Board : uint8_t {
  XteinkX4,
  XteinkX3,
  XteinkX3Uc8279,  // newer X3 production run: same board/glass, UC8279d controller
  XteinkX4Pro,     // ESP32-S3 sibling of the C3 X4: SSD1677 + GT911 touch + warm/cold frontlight
  XteinkX4Classic,  // ESP32-S3 "X4 Classic" (X4C): same panel/glass as the X4 Pro but NO touch and
                    // NO frontlight — those pins become four extra discrete front keys
  M5StackPaperColor,
  MurphyM3,
  MurphyM4,
  DeLink,
  LilyGoT5S3,
  M5PaperV11,
  Sticky,
  PaperMono,
  M5PaperS3,  // ESP32-S3 sibling of M5Paper v1.1: same ED047TC1 glass, no IT8951 — raw parallel via LovyanGFX
  EegoA4,     // EEGO Reader A4: ESP32-S3, UC8279C 768x552 SPI panel, GSLX680 touch, PCF8563 RTC
  OnePage,    // OnePage: ESP32-C61, SSD1677 800x480 SPI panel, 4-key ADC ladder + 3 side keys
  WsEpaper397,  // Waveshare ESP32-S3-ePaper-3.97: SSD1677 800x480, 3 keys + BOOT, AXP2101 PMIC
  MetalioEInk4,  // ESP32-S3, GDEM0397T81, CST816S, TCA9555
  Picco,        // Onyx Picco / BOOX Tiles: ESP32-S3 (16MB flash, 8MB octal PSRAM), SSD1677/2677 800x480 portrait,
                // capacitive touch, 2-ch I2C frontlight, 4-bit SDMMC, ADC battery. RE'd from retail
                // firmware.
  Silkscreen,    // Silkscreen open-hardware reader: ESP32-S3, SSD1677 800x480, 4-bit SDMMC, DS3231 RTC
  SeeedE1001,   // Seeed reTerminal E1001: ESP32-S3, UC8179 7.5" 800x480 SPI panel, 3 keys, microSD over SPI
};

// How the board reports button presses.
enum class InputStyle : uint8_t {
  XteinkAdcLadder,          // resistor ladder on two ADC pins (X3/X4)
  DigitalButtons,           // plain active-low GPIO buttons
  DigitalConfirmBackHold,   // confirm held > N ms synthesizes BACK (M5 PaperColor)
  DigitalConfirmPowerHold,  // confirm click, power hold on a shared GPIO
  DigitalFiveKey,           // 3 physical GPIO keys + synthesized events (Murphy M3)
  DigitalTwoButton,         // short up/down; holds synthesize back/confirm/power
  OnePageAdcLadder,         // OnePage: 4 front keys on GPIO4 ADC ladder + 3 side GPIO keys
  AdcLadders,               // data-driven ADC ladders (BoardProfile::adcLadders) + power GPIO
};

// Panel controller silicon. Drivers are selected from this at begin().
// LgfxEpd = a raw-parallel EPD with no on-glass controller, driven via LovyanGFX
// (e.g. ED047TC1 on LilyGo T5 S3).
// UC8179 and UC8279 are the UltraChip siblings that newer batches ship in place
// of the original controller (UC8179/UC8279 for the X4 family's SSD1677, UC8279d
// for the X3's UC8253). Same UC81xx KW command family, separate drivers. Which
// one a unit carries is resolved at boot by the display-bus probe (0x70 VER /
// 0x71 FLG read, which SSD1677 lacks; VER byte2 LUT_VER tells UC8179 from
// UC8279). NVS hw_calib/screenType is read for diagnostics only. See
// XteinkDetect::applyXteinkDisplayController.
// Paper Mono uses SSD1677 silicon with a board-specific driver and host-authored
// waveforms, so its profile reports the actual controller here.
enum class DisplayController : uint8_t {
  SSD1677 = 0,
  UC8253 = 2,
  ED2208 = 3,
  LgfxEpd = 4,
  IT8951 = 5,
  UC8279 = 6,
  UC8179 = 7,
  UC8279C = 8,  // EEGO A4 768x552 sibling of the UC8279 family (Uc8279cA4Driver)
  SSD2677 = 9
};

// Optional capacitive touch controller.
// Tma525c: Parade TMA525C (PIP protocol), Onyx Picco at I2C 0x24.
enum class TouchController : uint8_t { None, Chsc6x, Gt911, Ft5x06, Ft6336u, Gslx680, Cst816s, Tma525c };

// Optional audio output path. Murphy M3 ships an ES8388-compatible stereo
// codec (I2S slave, control over the shared touch I2C bus) — the contract was
// recovered from the OEM firmware dump; see the consumer's audio notes.
// M5 PaperColor ships an ES8311 mono codec + AW8737A speaker amp — the
// contract comes from the official pin map and M5Unified's speaker bring-up.
enum class AudioOutput : uint8_t { None, I2sDac, I2sEs8388, I2sEs8311, PwmBuzzer, MetalioModule };

// Optional addressable RGB LED strip. PaperColor has two RGB LEDs on GPIO21
// behind the M5PM1 LDO3V3 RGB rail.
enum class LedColorOrder : uint8_t { RGB, GRB };

constexpr int8_t PIN_UNASSIGNED = -1;

struct DisplayPins {
  int8_t sclk;
  int8_t mosi;
  int8_t cs;
  int8_t dc;
  int8_t rst;
  int8_t busy;
  int8_t powerEnable;
  // Internal pull-down on an active-high BUSY line that has no external pull, so
  // a missing or unplugged panel reads not-busy instead of floating. Defaulted so
  // existing initializers stay valid and keep a bare INPUT.
  bool busyPullDown = false;
  // The same for an UltraChip panel's active-low BUSY_N (the UC81xx X4 drivers'
  // BusyPolarity::UcIdleHigh, and on the Silkscreen 3.68" variant the X3 UC8279d
  // driver's X3TwoPhase): an internal pull-up while awake, so a missing panel reads
  // idle and the wait ends (a UcIdleHigh wait has no timeout; X3TwoPhase's runs to
  // its 30 s ceiling on a floating line). A board whose probe picks SSD1677 or an
  // UltraChip part at runtime sets both, and the bus applies the one matching the
  // driver. Read through BoardConfig::displayBusyPullUp().
  bool busyPullUp = false;
};

struct SdPins {
  int8_t sclk;
  int8_t miso;
  int8_t mosi;
  int8_t cs;
  int8_t powerEnable;
  bool separateSpi;
  uint32_t spiHz;  // 0 = use the SD manager default (40 MHz)
  // Polarity of powerEnable. true (default) = active-high (drive HIGH to power the
  // card, LOW to cut it) as on most boards. false = active-LOW enable (e.g. X4 Pro's
  // GPIO5, which gates the card while held LOW); the sleep path must then drive it
  // HIGH to power the card down. Defaulted so existing initializers stay valid.
  bool powerActiveHigh = true;
  // SDMMC mount power-cycles powerEnable (off 80 ms, on 120 ms) before each
  // attempt, as the X4 Pro's stock mountSD does. false just holds it on — for
  // boards whose enable also feeds other already-running peripherals (Picco).
  bool powerCycleOnMount = true;
};

// 4-bit SDMMC/SDIO wiring (e.g. de-link). SdFat can't drive SDIO, so a board with
// busWidth != 0 gets the native esp-idf SDMMC block device instead of SPI/SdFat.
struct SdmmcPins {
  int8_t clk;
  int8_t cmd;
  int8_t d0;
  int8_t d1;
  int8_t d2;
  int8_t d3;
  uint8_t busWidth;  // 0 = not an SDMMC board (use SdPins/SPI), 1 or 4 = SDMMC
  // Data clock cap in kHz. 0 = SDMMC_FREQ_DEFAULT (20 MHz).
  uint16_t maxFreqKhz = 0;
  // Internal pull-ups on CMD/D0-D3. Boards whose external bus pull-ups sit on the
  // switched card rail set false: pull-ups to the always-on rail back-feed a
  // gated card.
  bool internalPullups = true;
  // Real power cycle around the mount and before sleep: the bus is driven LOW
  // (pulls off) before the sd.powerEnable gate goes off, stays LOW for at least
  // powerOffMs, is released to Hi-Z before power-on, and the card settles for
  // powerOnSettleMs before host init. false keeps the legacy mount sequence.
  bool parkLowWhenOff = false;
  uint16_t powerOffMs = 20;
  uint16_t powerOnSettleMs = 20;
};

// The I2C fuel-gauge silicon a board carries. Each type has its own register map and
// init, so BatteryMonitor dispatches on it. Bq27220: TI command registers, no profile
// upload (LilyGo/X3). Cw2017: CellWise gauge that needs an 80-byte BATINFO battery
// profile loaded before it reports a valid SoC (Xteink X4 Pro). Cw2015: CellWise gauge
// with a 64-byte BATINFO profile; probed at runtime, and the board's ADC pin is used
// when it does not answer (EEGO A4).
// Axp2101: not a gauge chip but a PMIC whose fuel-gauge block reports SoC directly
// (Waveshare ESP32-S3-ePaper-3.97). Its registers live in Axp2101.h.
enum class GaugeType : uint8_t { Bq27220, Cw2017, Axp2101, Cw2015 };

// The I2C charger IC at batteryGauge.chargerAddr. All report CHRG_STAT in bits
// [4:3] of a status register (BQ25896 REG0B, SGM41562 and AW32001 REG08); SGM41562
// also reports input present in REG08 bit 1 and has a BATFET-off ship mode.
// Aw32001 is never set in a profile: BatteryMonitor switches an Sgm41562 profile to
// it at runtime when the AW32001 answers at 0x49 instead (some retail Picco units).
enum class ChargerType : uint8_t { Bq25896, Sgm41562, Aw32001 };

// I2C fuel-gauge / charger wiring (e.g. BQ27220 + BQ25896 on LilyGo T5 S3). When
// gaugeAddr != 0 (and FREEINK_BATTERY_I2C_GAUGE is set), BatteryMonitor reads the
// gauge over I2C instead of an ADC pin. chargerAddr is optional (0 = none) and
// only used for charge status.
struct BatteryGaugeConfig {
  int8_t i2cSda;
  int8_t i2cScl;
  uint32_t i2cHz;
  uint8_t gaugeAddr;    // BQ27220 = 0x55; CW2017 = 0x63; CW2015 = 0x62; 0 = no I2C gauge (use ADC)
  uint8_t chargerAddr;  // BQ25896 = 0x6B; SGM41562 = 0x03; 0 = none
  // Arduino I2C controller index: 0 = Wire, 1 = Wire1. Default 0. Set to 1 on
  // boards where the gauge sits on a different physical bus than another I2C
  // peripheral (e.g. Sticky's GT911 touch on Wire/SDA3-SCL2 vs gauge on
  // Wire1/SDA1-SCL0) so they don't fight over one controller. Only honored on
  // multi-bus SoCs (SOC_I2C_NUM > 1); single-bus parts (ESP32-C3) ignore it.
  uint8_t i2cBus = 0;
  GaugeType gaugeType = GaugeType::Bq27220;  // register map / init to use
  // BQ27220 cell capacity for BatteryMonitor::loadDesignCapacity(); 0 = leave it alone.
  uint16_t designCapacityMah = 0;
  ChargerType chargerType = ChargerType::Bq25896;  // register map for chargerAddr
};

struct InputPins {
  int8_t back;
  int8_t confirm;
  int8_t left;
  int8_t right;
  int8_t up;
  int8_t down;
  int8_t power;
  bool powerActiveHigh;  // true = pressed reads HIGH (INPUT_PULLDOWN); false = active-LOW (INPUT_PULLUP)
  int8_t adcLadderPin = PIN_UNASSIGNED;  // ADC pin for single resistor ladder (e.g. OnePage GPIO4)
  // Two-position slide switch, read with INPUT_PULLUP; "on" = the pin reads LOW.
  // Reported as a level (InputManager::isToggleSwitchOn), not as a button press.
  int8_t toggleSwitch = PIN_UNASSIGNED;
  // The power pin already has an external pull that defines its idle level, so it
  // is read as plain INPUT with both internal pulls off (digital and RTC domain).
  // An internal pull in parallel would move the pressed level toward VIH.
  bool powerExternalPull = false;
};

// Logical button indices used by data tables such as AdcLadderKey. They match
// InputManager::BTN_* (InputManager.h asserts it).
namespace LadderButton {
constexpr uint8_t Back = 0;
constexpr uint8_t Confirm = 1;
constexpr uint8_t Left = 2;
constexpr uint8_t Right = 3;
constexpr uint8_t Up = 4;
constexpr uint8_t Down = 5;
}  // namespace LadderButton

// One key of an ADC resistor ladder: calibrated millivolt window, inclusive.
struct AdcLadderKey {
  uint16_t minMv;
  uint16_t maxMv;
  uint8_t button;  // LadderButton::*
};

// A resistor ladder on one ADC pin (InputStyle::AdcLadders). A reading inside a
// key's window is that key; a saturated or >= releasedMinMv reading is released;
// anything else (chords, edges of a press) is ignored.
struct AdcLadder {
  int8_t pin = PIN_UNASSIGNED;
  uint8_t count = 0;
  AdcLadderKey keys[6] = {};
};

struct AdcLadderConfig {
  AdcLadder ladders[2] = {};
  uint16_t releasedMinMv = 0;  // 0 = only a saturated raw reading counts as released
  uint8_t oversample = 8;      // analogReadMilliVolts samples averaged per poll
  uint8_t stableSamples = 2;   // identical decodes (polls >= 5 ms apart) before a key commits
};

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
  int8_t pin = PIN_UNASSIGNED;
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

// Per-pin levels a board needs outside any driver's control. `boot` is applied
// first thing in setup() (holdPowerRails()), `sleep` just before deep sleep
// (PowerManager::powerDownRailsForSleep(), held through sleep). None leaves the
// pin alone at that point; InputNoPull configures an input with both pulls off.
enum class PinPark : uint8_t { None, Low, High, InputNoPull };

struct ParkedPin {
  int8_t pin = PIN_UNASSIGNED;
  PinPark boot = PinPark::None;
  PinPark sleep = PinPark::None;
};

// Capacitive touch panel description (TouchController::None disables it).
struct TouchConfig {
  TouchController controller;
  int8_t sda;
  int8_t scl;
  int8_t irq;
  int8_t reset;
  uint8_t i2cAddress;
  uint16_t rawMinX, rawMaxX;  // raw controller range, mapped to display coords
  uint16_t rawMinY, rawMaxY;
  bool synthesizeConfirm;  // emit a CONFIRM button event on tap
  uint8_t i2cAddressAlt;   // alternate I2C address to probe (GT911 0x14; 0 = none)
  // Asserted level of the irq pin (true = LOW). Reported by
  // InputManager::touchWakeIrqActiveLow() so a host can arm the right level as a
  // light-sleep wake source; the GT911 INT-wake path also refuses to configure a
  // profile that claims active-high, since it only programs a low-level hold.
  bool irqActiveLow;
  // GT911 point-frame layout: false = datasheet standard (track-id at 0x8150, so
  // coords start at byte 1); true = coords start at byte 0 (no track-id), as seen
  // on M5Paper's GT911 which boots without a reset/config dance. Ignored (CHSC6x).
  bool gt911CoordsAtByte0;
  // Touch power-rail enable. PIN_UNASSIGNED on boards whose touch controller is always
  // powered; otherwise driven to its ON level before the reset/probe on boards that
  // gate it (e.g. Sticky's active-high TOUCH_EN, or the X4 Pro's active-low GPIO2).
  // Default keeps existing initializers valid.
  int8_t powerEnable = PIN_UNASSIGNED;
  // Touch-to-panel mounting correction, applied to the raw coords so the touch
  // frame aligns with the display's NATIVE (panel) frame before orientation
  // mapping. swapXY first (digitizer rotated 90° vs panel, e.g. Sticky's portrait
  // sensor on a landscape panel), then per-axis flip. rawMinX/MaxX/etc describe the
  // POST-swap (panel) axes. Defaults = aligned. The display orientation is handled
  // separately by GfxRenderer::tapToLogical, so taps follow rotation automatically.
  bool swapXY = false;
  bool flipX = false;
  bool flipY = false;
  // Capacitive home key below the panel, reported by the touch controller itself
  // (GT911 "have key" status bit 0x10, surfaced as InputManager::wasHomeKeyPressed()).
  // Lets firmware move "exit to home" off a swipe gesture on boards that have one.
  bool hasHomeKey = false;
  // Polarity of powerEnable. true (default) = active-high (drive HIGH to power the
  // controller). false = active-LOW (drive LOW to power it, e.g. X4 Pro's GPIO2). The
  // reset path drives the ON level; the sleep path drives the OFF level.
  bool powerEnableActiveHigh = true;
  // The panel may be fitted without a touch layer. When neither `controller` nor
  // `fallbackController` answers, touch is switched off for the session
  // (`controller` becomes None, so hasTouch() is false) and the result is kept in
  // RTC memory, so deep-sleep wakes skip the probe; a cold boot probes again.
  // Without it, a board whose controllers do not answer keeps `controller` and
  // caches nothing.
  bool optional = false;
  // Hardware reset before the first transaction: `reset` LOW for at least
  // resetPulseMs, then HIGH for at least resetSettleMs. 0 = the controller's
  // existing begin sequence. Honoured by the FT5x06 path.
  uint8_t resetPulseMs = 0;
  uint16_t resetSettleMs = 0;
  // Second controller probed when `controller` does not answer, at fallbackAddr
  // (a GT911 also tries i2cAddressAlt). None = no fallback.
  TouchController fallbackController = TouchController::None;
  uint8_t fallbackAddr = 0;
  // Send the controller its lowest-power command at every deep-sleep entry
  // (InputManager::prepareTouchForSleep): for panels on an always-on rail.
  bool hibernateInSleep = false;
  // The board keeps its physical navigation keys when touch is present, so the
  // key-only UI (button hints, front-button remap) stays. See hasFrontButtons().
  bool buttonsAlongsideTouch = false;
  // A FocalTech controller counts as found only when its chip id (0xA3) is one
  // (ProbeChecks.h). The id is read before anything is written, and a device
  // that answers with another id is left alone: no probe writes, no sleep
  // command. For a bus where another device may sit at the touch address (an
  // expansion header). Needs FREEINK_CAP_PROBE_IDENTITY; read through
  // BoardConfig::touchIdentityCheck().
  bool requireFocalTechId = false;
};

// PWM frontlight description (gpio == PIN_UNASSIGNED disables it).
struct FrontlightConfig {
  int8_t gpio;  // primary channel: the sole LED on a single-channel board, or the "cool"
                // channel of a warm/cool pair.
  uint32_t pwmFrequency;
  uint8_t pwmResolutionBits;
  bool activeHigh;
  // Optional second PWM channel for a warm/cool color-temperature frontlight (e.g. the
  // Xteink X4 Pro: cool=gpio GPIO8, warm=gpioWarm GPIO9). PIN_UNASSIGNED on single-channel
  // boards (de-link / LilyGo / Murphy), where setColorTemperature() stays a no-op. The warm
  // channel shares the primary's frequency / resolution / active level. FrontlightManager
  // treats `gpio` as cool and `gpioWarm` as warm; if a board's pair is physically reversed,
  // the color-temperature direction inverts (cosmetic, and user-flippable in firmware).
  int8_t gpioWarm = PIN_UNASSIGNED;
  // Paper Mono: the frontlight PWM is generated by the M5PM1 PMIC (its GPIO3
  // routed to alt-function PWM0 drives an AW9967 boost LED driver), not by an
  // ESP LEDC channel. `gpio` stays PIN_UNASSIGNED (ESP GPIO3 is a button
  // there!); FrontlightManager talks to the PMIC over I2C instead. The AW9967
  // is fed from the EPD rail, so the frontlight only lights while EPD power is
  // on. pwmFrequency still applies (PM1 PWM_FREQ register); resolution is the
  // PM1's fixed 12 bits.
  bool viaPm1Pwm = false;
  // Enable-gated LED driver (e.g. TI TPS923610, whose ADIM input is both the
  // enable and the analog dimming input). Setting colorSelectGpio,
  // enablePulseUs or monitorAdc moves the LEDC light onto the gated path in
  // FrontlightManager: while dark, `gpio` is a plain GPIO output held at the
  // inactive level instead of an LEDC output at duty 0.
  //
  // One push-pull GPIO that picks which LED string conducts. Without
  // colorBlendHz it is a fixed warm/cool selection: warm when the colour
  // temperature is >= 50%, changed only while `gpio` is held dark. It rests at
  // the cool level while the light is off.
  int8_t colorSelectGpio = PIN_UNASSIGNED;
  bool colorSelectWarmHigh = true;  // colorSelectGpio level that selects the warm string
  // Enable pulse: when lighting from dark, `gpio` is driven active as a plain
  // GPIO for this long before the PWM carrier starts. 0 = no pulse. Repeated
  // whenever the light was dark for 2 ms or more (the TPS923610 shuts down
  // after 2.5 ms LOW).
  uint16_t enablePulseUs = 0;
  // Minimum time `gpio` stays dark before the next enable, counted from when
  // the light went dark (TPS923610: >= 3 ms also clears a latched OVP).
  uint8_t offDwellMs = 0;
  // LED supply over-voltage monitor: an ADC pin sensing the LED rail through a
  // divider, read every 100 ms while lit. V_LED = mV * monitorScaleX1000 / 1000.
  // Above monitorTripMv the light goes dark and FrontlightManager::fault()
  // latches: the light stays dark at any brightness, on() included, until it is
  // switched off (brightness 0) or clearFault() is called; the next non-zero
  // brightness then runs the full enable sequence. Off when any is unset/0.
  int8_t monitorAdc = PIN_UNASSIGNED;
  uint16_t monitorScaleX1000 = 0;
  uint16_t monitorTripMv = 0;
  // Load probe (needs the monitor and FREEINK_CAP_FRONTLIGHT_PROBE): after every
  // enable pulse the monitor is read every loadProbePeriodMs for this many ms,
  // on its timer (the caller does not wait), before its 100 ms ticks start. Any
  // reading above monitorTripMv in that window means the selected string has no
  // load: the light goes dark at once and FrontlightManager::load() /
  // stringMissing() record it, apart from a trip in use. With a colour select,
  // the other string is then tried. 0 = no probe.
  uint16_t loadProbeWindowMs = 0;
  // After a trip leaves the boost output charged near its over-voltage level,
  // the colour select moves only once the LED rail reads this many volts or
  // less (waited for at most 4 s), so that charge does not discharge through a
  // string on the other side. 0 = no wait.
  uint8_t railSafeV = 0;
  // Reading interval inside the load-probe window (loadProbeWindowMs).
  uint8_t loadProbePeriodMs = 20;
  // Colour blending on colorSelectGpio (needs FREEINK_CAP_FRONTLIGHT_PROBE): a
  // colour temperature strictly between 0 and 100% runs the colour select as an
  // LEDC carrier at this frequency (pwmResolutionBits), its duty the warm share,
  // with the light lit. The strings share the boost and its current setting, so
  // the brightness holds while the mix moves. A blend runs only once each string
  // has lit through a probe since the chip last reset; a string missing would
  // leave the other one carrying the whole current for its share of each
  // period, which the monitor cannot see. 0 = fixed selection.
  uint32_t colorBlendHz = 0;
  // A blend's second string, before both have lit since the reset: the colour
  // select moves to it while the first string is lit, as every blend edge does,
  // and the monitor is read for this many ms (every loadProbePeriodMs) instead
  // of a dark gap, a re-enable and a full loadProbeWindowMs. 0 = go dark and run
  // the full window.
  uint16_t blendConfirmWindowMs = 0;
  // Boost-driver floors, in permille of full duty. Zero on boards whose LED
  // hangs directly off the PWM pin, which leaves the dimming curve untouched.
  //
  // On a board that PWMs a boost converter's EN pin, an on-time shorter than the
  // boost's start-up window produces NO light rather than dim light, so a
  // perceptual dimming curve has to land its bottom on the boost's floor rather
  // than on one duty LSB.
  //   minStartPermille: lowest duty the boost reliably IGNITES from cold.
  //   minHoldPermille:  lowest duty it stays lit at once running (<= start;
  //                     FrontlightManager bridges the gap with a brief kick at
  //                     start level when turning on into the hold band).
  uint16_t minStartPermille = 0;
  uint16_t minHoldPermille = 0;
  // 0 preserves the original curve. Otherwise 1..100% spans legacy 1% to this endpoint.
  uint8_t maximumLegacyPercent = 0;
  uint16_t restoreHoldoffMs = 0;
  // First enable after reset: idle-rail bounds and minimum rise in the probe window.
  // Zero disables these checks on existing profiles.
  uint16_t startupIdleMinMv = 0;
  uint16_t startupIdleMaxMv = 0;
  uint16_t startupRiseMinMv = 0;
};

// I2C frontlight controller (LM3630A on the EEGO A4). The controller is driven
// over a board I2C bus with a separate enable GPIO; the enable is also the
// hardware probe: an unpopulated optional circuit (some retail A4 units ship
// without a frontlight) never ACKs, so FrontlightManager only reports present()
// after a successful probe.
// Lm3630a: TI single-die backlight (EEGO A4), one brightness bank split into
// warm/cool. PiccoDualLed: the Onyx Picco's dual-channel warm/cool I2C LED driver
// at 0x38 (reg0 enable, reg3 cool PWM, reg4 warm PWM, reg5/6 per-channel current),
// driven from a recovered 10x10x4 brightness/color-temp LUT — see FrontlightManager.
enum class I2cFrontlightController : uint8_t { None, Lm3630a, PiccoDualLed };
struct I2cFrontlightConfig {
  I2cFrontlightController controller;
  int8_t sda;
  int8_t scl;
  uint32_t i2cHz;
  uint8_t address;
  int8_t enable;
};
constexpr I2cFrontlightConfig NO_I2C_FRONTLIGHT = {I2cFrontlightController::None, PIN_UNASSIGNED, PIN_UNASSIGNED, 0,
                                                   0, PIN_UNASSIGNED};

// Audio output description (AudioOutput::None disables it).
struct AudioConfig {
  AudioOutput output;
  int8_t bclk;    // I2S bit clock (unused for PWM buzzer)
  int8_t lrclk;   // I2S word select (unused for PWM buzzer)
  int8_t dout;    // I2S data out, or the PWM pin for a buzzer
  int8_t mclk;    // I2S master clock (PIN_UNASSIGNED if not wired)
  int8_t enable;  // codec power / rail enable pin (PIN_UNASSIGNED if none)
  bool enableActiveHigh;
  int8_t ampEnable;  // separate speaker-amp enable (e.g. AW8737A SPK_EN), held
                     // high only while playing; PIN_UNASSIGNED if none. Active-high.
  int8_t codecSda;   // codec control I2C — may be a shared bus (e.g. touch)
  int8_t codecScl;
  uint8_t codecAddr;  // 7-bit codec address, 0 = no control codec
  int8_t buzzer;      // separate LEDC tone pin (PIN_UNASSIGNED if none)
};

struct LedConfig {
  int8_t data;
  uint8_t count;
  LedColorOrder colorOrder;
  bool pmicRgbPower;  // true = enable M5PM1 RGB LED power rail before use
  // Paper Mono: one discrete RGB LED with no addressable controller — red is
  // the M5PM1's LED output (PWR_CFG bit 4), green/blue are M5IOE1 pins IO8/IO9.
  // On/off per channel (no per-channel intensity); `data` stays PIN_UNASSIGNED.
  bool paperMonoDiscrete = false;
};

// Microphone input path (MicInput::None disables it). PDM mics (e.g. the Sticky's
// MSM261DDB020) need a clock out + data in; `enable` powers the mic rail.
enum class MicInput : uint8_t { None, Pdm, MetalioModule };
struct MicConfig {
  MicInput input;
  int8_t clk;     // PDM clock (output to mic)
  int8_t data;    // PDM data (input from mic)
  int8_t enable;  // mic power/enable pin (PIN_UNASSIGNED if none)
  bool enableActiveHigh;
};

enum class RtcType : uint8_t { None, Pcf8563, Ds3231, Rx8130, Pcf85063 };
enum class ImuType : uint8_t { None, Lsm6ds3, Qmi8658, Sc7a20h, Bmi270 };

// On-board I2C sensors sharing one bus (e.g. the Sticky's RTC + temp/humidity +
// IMU on SDA1/SCL0, the same bus as its fuel gauge). Each addr is 0 when that
// sensor is absent; the matching sensor lib reads its addr from here.
struct SensorsConfig {
  int8_t i2cSda;
  int8_t i2cScl;
  uint32_t i2cHz;
  uint8_t rtcAddr;           // PCF8563 = 0x51, DS3231 = 0x68; 0 = none
  uint8_t tempHumidityAddr;  // SHT40 = 0x44; 0 = none
  uint8_t imuAddr;           // LSM6DS3TR-C = 0x6A, QMI8658 = 0x6B/0x6A, BMI270 = 0x68/0x69; 0 = none
  uint8_t i2cBus = 0;        // 0 = Wire, 1 = Wire1 on multi-bus SoCs
  RtcType rtcType = RtcType::None;
  ImuType imuType = ImuType::None;
  // IMU mount correction, applied to raw accel + gyro samples so Imu::read()
  // reports a board-independent frame: gyro X = the portrait left/right tilt
  // axis, gyro Y = the landscape one (the X3/X4 convention existing consumers
  // assume). swapXY first (IMU rotated 90° on the PCB), then per-axis sign
  // flip — same ordering as TouchConfig's swapXY/flip mapping.
  bool imuSwapXY = false;
  bool imuFlipX = false;
  bool imuFlipY = false;
  // RTC low-power init: on a DS3231, clear EN32KHZ (status bit 3, powers up set);
  // on a PCF85063-class part, set the CLKOUT frequency field to "off".
  bool rtcLowPower = false;
  // Second RTC footprint probed when rtcAddr does not answer (0 = none).
  RtcType rtcFallbackType = RtcType::None;
  uint8_t rtcFallbackAddr = 0;
  // The RTC has no backup supply, so losing time is routine: firmware should
  // fetch the time again whenever the RTC reports it invalid, not only once.
  bool rtcResyncWhenInvalid = false;
  // Bus care for pull-ups on an always-on rail (SharedI2c.h): the first begin of
  // the bus in a boot clocks it free if a slave holds SDA LOW, and
  // releaseSensorBusForSleep() ends it and leaves SDA/SCL released before deep
  // sleep. A line held LOW costs 3.3 V / R_pull-up for as long as it stays LOW.
  bool i2cBusRecovery = false;
  // A DS3231 counts as found only when its registers show the DS3231 pattern
  // (ProbeChecks.h), read before its control and status registers are written;
  // another device at its address is left alone and the fallback RTC is tried.
  // Needs FREEINK_CAP_PROBE_IDENTITY; read through BoardConfig::rtcIdentityCheck().
  bool rtcIdentityCheck = false;
};

// How the panel is mounted relative to the driver's native scan. Any board injects
// its own mirroring here; a 180° rotation is mirrorX && mirrorY. (90°/270° need a
// software transpose — they swap width/height and aren't expressible by panel RAM
// addressing alone — so they are not a flag here.)
struct DisplayOrientation {
  bool mirrorX;  // reverse source/column (X) order
  bool mirrorY;  // reverse gate/row (Y) order
};

// Power-rail latch pins a battery-powered board must drive HIGH early in boot
// to keep itself on (PWR_HOLD / PWR_LOCK style latches, e.g. the Sticky's
// GPIO45/46). Board truth lives here; asserting them is firmware policy — see
// holdPowerRails(). Releasing the pins later is a software power-off.
struct PowerConfig {
  int8_t latch0 = PIN_UNASSIGNED;
  int8_t latch1 = PIN_UNASSIGNED;
  // Battery-charger enable input (e.g. the Sticky's EN_BAT_CHGn -> BQ25616 /CE
  // on GPIO39). holdPowerRails() drives it to its active level and latches it
  // with gpio_hold_en so the charger stays enabled awake AND through deep sleep.
  // Left unmapped, an S3 JTAG-group pin like GPIO39 keeps its reset-default weak
  // pull-up while the firmware runs — /CE sits high and the device won't charge
  // until sleep isolates the pad and lets the line float back to enabled.
  int8_t chargeEnable = PIN_UNASSIGNED;
  bool chargeEnableActiveHigh = false;  // "n"-suffixed enables are active-low
  // Battery voltage (mV, after the divider) at or below which firmware puts the
  // board to sleep while it runs on the cell. 0 = no cutoff. See
  // BatteryMonitor::isBelowCutoff().
  uint16_t lowBatteryCutoffMv = 0;
  // Longest wait at deep-sleep entry for the power button to be released
  // (PowerManager::deepSleepUntilPowerButton()). A button still pressed after
  // this long (a stuck key, a press in a bag) sleeps until its release instead,
  // and that wake goes straight back to sleep (PowerManager::takeReleaseWake()).
  // 0 = wait for the release however long it takes.
  uint16_t releaseWaitMaxMs = 0;
  // The consumer decides sleep-or-boot on a power-button wake right after the
  // hold check, before storage, settings, touch, display or radio start.
  bool earlyWakeDecision = false;
  // Consecutive abnormal resets (panic, watchdog, brown-out, aborted sleep entry)
  // after which the consumer goes straight back to sleep without starting
  // storage, display or radio (PowerManager::countAbnormalResets()). 0 = off.
  uint8_t abnormalResetLimit = 0;
  // How far the lowBatteryCutoffMv reading may sag while the radio is on: the
  // cutoff then compares against lowBatteryCutoffMv minus this (the divider
  // reads the cell behind its protection FETs, which drop I x R under load).
  uint16_t cutoffRadioAllowanceMv = 0;
  // Lowest battery reading (mV, same divider as the cutoff) at which firmware
  // may write a new image (OTA, SD flash) while running on the cell. 0 = no
  // check.
  uint16_t firmwareUpdateMinMv = 0;
  // On battery, the longest the consumer stays awake with no input and no
  // network client traffic, including screens that hold auto-sleep off and the
  // "never" timeout. Minutes, 0 = no ceiling.
  uint8_t awakeCeilingMin = 0;
  // Screens whose work has ended stop spinning the loop, and network screens
  // switch the radio off (or back to modem sleep where a later step needs it)
  // as soon as their work has ended, instead of when the user leaves them.
  bool radioOffWhenIdle = false;
  // After a power-button wake, the consumer sleeps again on battery when no key,
  // touch or tilt input arrives within this many seconds. 0 = off.
  uint16_t wakeNoInputTimeoutS = 0;
  // Seconds the consumer stays on a dead-end storage-error screen (no card) on
  // battery before it sleeps. 0 = the normal sleep timeout.
  uint8_t storageErrorSleepS = 0;
  // On battery, the longest the consumer stays awake with no key, touch or tilt
  // input, whatever else keeps it awake (network client traffic included).
  // Minutes, 0 = no cap.
  uint8_t awakeInputCapMin = 0;
  // A key ladder may be built without its pull-up (no keys on it), and a
  // floating ladder pin reads phantom keys that hold the board awake. At every
  // reset but a deep-sleep wake, InputManager::begin() reads each ladder pin
  // with the internal pull-down and then the pull-up, and switches a floating
  // one off for the session (its pin PIN_UNASSIGNED), then turns both pulls
  // off. The result is kept in RTC memory for deep-sleep wakes.
  bool ladderPresenceProbe = false;
  // The power pin must idle at a valid logic level, or its wake fires at once
  // or never. PowerManager::checkPowerPinIdle() reads it on the ADC at every
  // reset but a deep-sleep wake (radio off); idling between the logic levels,
  // it is switched off for the session (input.power PIN_UNASSIGNED), so no
  // sleep arms it and the board sleeps with no wake source (reset starts it).
  bool powerPinIdleCheck = false;
  // Data for the consumer: on external power with the battery reading below
  // BatteryMonitor::CELL_PRESENT_MIN_MV, or while the charge-status ladder shows
  // the charger's no-battery blink (the charger then holds the battery node near
  // its float voltage), there is no cell, or one too flat for the charger to
  // start, so the UI says so instead of showing a charge state.
  bool noChargeableCellNotice = false;
};

// Panel rows/columns the device's bezel physically overlaps, in the panel's
// native portrait frame; firmware keeps content out of them. The default is
// the value CrossPoint historically hardcoded for every board (tuned on the
// X4 bezel) — override per profile as boards are measured.
struct ViewableInsets {
  uint8_t top = 9;
  uint8_t right = 3;
  uint8_t bottom = 3;
  uint8_t left = 3;
};

// Display-controller probe policy (XteinkDetect's applyXteinkDisplayController()),
// read through BoardConfig::displayProbePolicy(): without
// FREEINK_CAP_DISPLAY_PROBE_POLICY that returns these defaults, which are the
// X4-family rule.
struct DisplayProbeConfig {
  // The build set displayController: nothing is probed or cached.
  bool forced = false;
  // What an UltraChip probe answer selects. UC8179 (default): LUT_VER
  // 0x02/0x03/0x67/0x68/0x69 selects UC8279 and anything else UC8179. UC8279:
  // every UltraChip answer, whatever its LUT_VER, which is kept as
  // displayControllerVariant (a board that links no UC8179 driver). Such a board
  // carries no UC8253, so a FLG driven the same on both passes is an UltraChip
  // answer on its own.
  DisplayController ultraChipController = DisplayController::UC8179;
  // Keep the verdict in RTC memory and reuse it on a deep-sleep wake instead of
  // probing again. Any other reset probes; an inconclusive verdict is not kept.
  // Both probe passes then take the vendor 50 ms reset. The wake's first panel
  // reset checks the cached controller against the idle BUSY level, and a UC
  // BUSY_N wait is capped (FreeInkDisplay's EpdBus).
  bool cacheAcrossDeepSleep = false;
  // The panel is Xteink X4-class glass (4.26" 800x480) on whichever controller
  // the probe finds, or the X3's 3.68" glass on the Silkscreen variant, so the
  // consumer applies its X4 panel policies to it (CrossPoint's
  // xteinkClassPanel() reads this).
  bool x4ClassPanel = false;
};

// GPIO-driven vibration motor, PWM duty controls drive strength.
// Frequency is board configuration, not the pattern repetition rate.
struct HapticConfig {
  int8_t gpio = PIN_UNASSIGNED;
  bool activeHigh = true;
  uint32_t pwmFrequency = 20000;
};

struct BoardProfile {
  Board board;
  const char* name;
  InputStyle inputStyle;
  DisplayController displayController;
  uint16_t displayWidth;
  uint16_t displayHeight;
  DisplayPins display;
  uint32_t displaySpiHz;  // 0 = use the panel driver's controller-appropriate default
  SdPins sd;
  InputPins input;
  int8_t batteryAdc;
  int8_t batteryChargeStatus;
  float batteryDividerMultiplier;
  int8_t usbDetect;
  TouchConfig touch;
  FrontlightConfig frontlight;
  AudioConfig audio;
  LedConfig leds;
  DisplayOrientation orientation;   // panel mount transform (mirrorX/mirrorY)
  SdmmcPins sdmmc;                  // 4-bit SDMMC wiring (busWidth 0 = use SPI/SdFat)
  BatteryGaugeConfig batteryGauge;  // I2C fuel gauge (gaugeAddr 0 = use ADC pin)
  // Microphone (PDM in). Defaulted so existing profiles need no change; a board
  // with a mic sets it. PIN_UNASSIGNED is -1 — do NOT rely on zero-init here.
  MicConfig mic = {MicInput::None, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, true};
  // On-board I2C sensors (RTC / temp+humidity / IMU). Defaulted to "none"; a
  // board with sensors sets the bus pins + each present sensor's address.
  SensorsConfig sensors = {PIN_UNASSIGNED, PIN_UNASSIGNED, 0, 0, 0, 0, 0, RtcType::None, ImuType::None};
  // UI scale multiplier the firmware applies to its theme metrics and chrome fonts.
  // 1.0 keeps the original button-era pixel sizes. Touch devices bump this so rows,
  // buttons, and tap targets are finger-sized: these panels are ~220-235 PPI, so a
  // 30px row is only ~3mm. Per-board and hand-tuned (PPI alone can't tell the 4.26"
  // X4 from the 3.97" Sticky); the firmware owns how it maps to metrics/fonts.
  float uiScale = 1.0f;
  // Power-rail latch pins (see PowerConfig). Defaulted so existing profiles
  // need no change; a board with a latch sets it.
  PowerConfig power = {};
  // Panel-controller variant byte, filled in at boot by the display probe when it
  // matters (UC8279 800x480: VER byte2 LUT_VER, 0x02 vs 0x68 — selects which AA
  // waveform table the driver uploads). 0 = not probed / not applicable.
  uint8_t displayControllerVariant = 0;
  // Bezel-covered edge insets. Defaulted so existing profiles need no change;
  // a measured board overrides it.
  ViewableInsets viewableInsets = {};
  // Polarity of batteryChargeStatus. Default is the MCP73832-style /STAT that
  // every earlier board uses: open-drain, LOW = charging, read with the internal
  // pull-up. true = the line is push-pull driven HIGH while charging and carries
  // no pull (the X4 Pro's GPIO21, recovered from the stock Cw2017PowerHal —
  // stock configures it input/no-pull and reports the raw level).
  bool batteryChargeStatusActiveHigh = false;
  // I2C frontlight (LM3630A). Defaulted so existing profiles need no change;
  // a board with one sets it (EEGO A4).
  I2cFrontlightConfig i2cFrontlight = NO_I2C_FRONTLIGHT;
  HapticConfig haptic = {};
  // Pixels the firmware lowers its header band's top edge (status line, title)
  // from the theme's fixed position; the band's bottom edge stays put.
  // Defaulted so existing profiles need no change.
  int8_t headerOffsetY = 0;
  // Radius of the panel's rounded viewable corners. Chrome placed in a corner
  // (header status line, footer readouts) keeps at least this far from the
  // side edges; viewableInsets stays the straight-edge clearance.
  uint8_t cornerRadius = 0;
  // Bottom tab bar fit to the panel: pixels it moves down, its drawn height as
  // a percent of the theme's (bottom-aligned in the theme's slot, so the layout
  // above keeps its size), and the share of the row its tabs spread across
  // (centered). Defaults keep the theme's layout.
  int8_t tabBarOffsetY = 0;
  uint8_t tabBarHeightPct = 100;
  uint8_t tabBarWidthPct = 100;
  // WiFi transmit-power ceiling in 0.25 dBm units (esp_wifi_set_max_tx_power),
  // applied whenever WiFi starts. 0 = the radio's default.
  uint8_t wifiMaxTxPower = 0;
  // Polarity of `usbDetect`. Default matches the documented "HIGH = USB present".
  // False = the pin is driven LOW while a cable is attached (M5Stack PaperS3:
  // measured floating/pull-up/pull-down all read 0 with USB connected), so
  // consumers must read it with a pull-up and invert.
  bool usbDetectActiveHigh = true;
  // Pixels the firmware lowers its bottom status line (toward the screen edge)
  // from the theme's position.
  int8_t statusBarOffsetY = 0;
  // Side clearance for chrome in the bottom corners (status line, footer
  // readouts) when those corners need more room than cornerRadius. 0 = use
  // cornerRadius.
  uint8_t bottomCornerRadius = 0;
  // The fields below come after every upstream field, so upstream's positional
  // profile initializers keep lining up. A profile that sets them (SILKSCREEN)
  // uses designated initializers, which a later upstream append cannot shift.
  //
  // Boot and sleep levels for pins no driver owns at those moments (see
  // ParkedPin). Empty by default.
  ParkedPin parkedPins[8] = {};
  // Key windows for InputStyle::AdcLadders. Empty by default.
  AdcLadderConfig adcLadders = {};
  // Analog charge-status ladder (pin PIN_UNASSIGNED = none).
  ChargeStatusLadder chargeLadder = {};
  // Display-controller probe policy. The defaults are the X4-family rule.
  DisplayProbeConfig displayProbe = {};
};

constexpr TouchConfig NO_TOUCH = {TouchController::None,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  0,
                                  0,
                                  0,
                                  0,
                                  0,
                                  false,
                                  0,
                                  false,
                                  false};

// LilyGo T5 S3 Pro Lite GT911 touch (shared I2C bus). The digitizer reports a
// portrait 540x960 frame on the landscape 960x540 panel, so swap axes into the
// panel-native display frame before app-level orientation mapping.
// hasHomeKey=true: the board HAS a capacitive home key below the panel. The vendor
// wiki's button list ("RST + BOOT + IO48 + PWR") omits it entirely, so it was found
// by tracing the GT911 status bit (0x10) on hardware. InputManager reads that bit
// unconditionally, so detection always worked -- it was the consumers gated on this
// flag (wasHomeGesture()/wasHomeKeyHold()) that discarded every press. On a board
// with one physical nav key that is a real loss.
constexpr TouchConfig LILYGO_T5_PRO_GT911 = {
    TouchController::Gt911, 39,   40,    3,    9, 0x5D, 0, 959, 0, 539, false, 0x14, false, true,
    PIN_UNASSIGNED,         true, false, true, true};  // powerEnable, swapXY, flipX, flipY, hasHomeKey
constexpr FrontlightConfig NO_FRONTLIGHT = {PIN_UNASSIGNED, 0, 0, true};
constexpr AudioConfig NO_AUDIO = {AudioOutput::None,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  true,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  PIN_UNASSIGNED,
                                  0,
                                  PIN_UNASSIGNED};
constexpr LedConfig NO_LEDS = {PIN_UNASSIGNED, 0, LedColorOrder::GRB, false};
constexpr LedConfig M5_PAPERCOLOR_LEDS = {21, 2, LedColorOrder::GRB, true};  // bench-verified GRB

// Defaults matching the BoardProfile member initializers, so a profile can set a
// trailing field (e.g. uiScale) positionally without spelling out the literals.
constexpr MicConfig NO_MIC = {MicInput::None, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, true};
constexpr SensorsConfig NO_SENSORS = {PIN_UNASSIGNED, PIN_UNASSIGNED, 0, 0, 0, 0, 0, RtcType::None, ImuType::None};

// Murphy M3 audio, recovered from the OEM firmware: ES8388-compatible codec at
// 7-bit I2C 0x10 on the shared touch bus (SDA=13/SCL=12, 100 kHz), I2S master
// on BCLK=40/WS=39/DOUT=41/MCLK=42 (DIN unused). GPIO43 is driven HIGH by the
// stock board init and is preserved here as the enable line (not proven to be
// audio-specific, but the OEM bring-up notes say keep it high). GPIO46 carries
// a separate LEDC tone/buzzer path. No separate amp-enable pin.
constexpr AudioConfig MURPHY_AUDIO = {AudioOutput::I2sEs8388, 40, 39, 41,   42, 43, true,
                                      PIN_UNASSIGNED,         13, 12, 0x10, 46};

// M5 PaperColor audio, from the official pin map (docs.m5stack.com/en/core/
// PaperColor) and M5Unified's speaker bring-up: ES8311 mono codec at 7-bit I2C
// 0x18 on the system bus (SDA=3/SCL=2 — shared with the M5PM1 PMIC, same
// 100 kHz), I2S master on BCLK=40/WS=41/DOUT=38. The MCLK line (GPIO42) is
// deliberately left unwired: like M5Unified, the codec derives its clock from
// BCLK (reg 0x01=0xB5 / 0x02=0x18), which makes the init sample-rate-agnostic.
// GPIO45 (AUDIO_PWR_EN) powers the codec/mic rail; GPIO46 (SPK_EN) enables the
// AW8737A speaker amp and is raised only while playing. The ES7210 mic ADC
// (0x40) is not driven.
constexpr AudioConfig M5_PAPERCOLOR_AUDIO = {
    AudioOutput::I2sEs8311, 40, 41, 38, PIN_UNASSIGNED, 45, true, 46, 3, 2, 0x18, PIN_UNASSIGNED};

// Sticky has no output codec (PDM mic in only) — just the LEDC buzzer on GPIO48,
// driven by the Buzzer lib. output=None so hasAudio() stays false; the buzzer
// field carries the tone pin (mirrors how MURPHY_AUDIO carries its buzzer).
constexpr AudioConfig STICKY_AUDIO = {AudioOutput::None,    PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED,
                                      PIN_UNASSIGNED,       PIN_UNASSIGNED, true,           PIN_UNASSIGNED,
                                      PIN_UNASSIGNED,       PIN_UNASSIGNED, 0,              48};
// M5Stack PaperS3 has no output codec — just the LEDC buzzer on GPIO21 (per the
// official pin map and M5Unified's buzzer speaker config). Same shape as Sticky.
constexpr AudioConfig M5_PAPERS3_AUDIO = {AudioOutput::None,    PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,       PIN_UNASSIGNED, true,           PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,       PIN_UNASSIGNED, 0,              21};
constexpr DisplayOrientation NO_FLIP = {false, false};   // native scan
constexpr DisplayOrientation ROTATE_180 = {true, true};  // upside-down mount
constexpr DisplayOrientation MIRROR_X = {true, false};   // horizontal mirror
constexpr DisplayOrientation MIRROR_Y = {false, true};   // vertical mirror
constexpr SdmmcPins NO_SDMMC = {
    PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0};
constexpr BatteryGaugeConfig NO_GAUGE = {PIN_UNASSIGNED, PIN_UNASSIGNED, 0, 0, 0};  // ADC battery

// Shared display SPI default for every Xteink board and controller variant.
constexpr uint32_t XTEINK_DISPLAY_SPI_HZ = 10000000u;

// --- Xteink X4 — ESP32-C3, SSD1677 (800x480) ---------------------------------
// Default 10 MHz, like the other Xteink profiles. Preserve the explicit legacy
// 40 MHz opt-in for consumers that have validated it on their hardware.
#ifdef FREEINK_X4_OVERCLOCK_SPI
#define FREEINK_X4_DISPLAY_SPI_HZ 40000000u
#else
#define FREEINK_X4_DISPLAY_SPI_HZ 10000000u
#endif
constexpr BoardProfile XTEINK_X4 = {Board::XteinkX4,
                                    "xteink_x4",
                                    InputStyle::XteinkAdcLadder,
                                    DisplayController::SSD1677,
                                    800,
                                    480,
                                    {8, 10, 21, 4, 5, 6, PIN_UNASSIGNED},
                                    FREEINK_X4_DISPLAY_SPI_HZ,  // displaySpiHz — see FREEINK_X4_OVERCLOCK_SPI above
                                    {PIN_UNASSIGNED, 7, PIN_UNASSIGNED, 12, PIN_UNASSIGNED, false, 0},
                                    {0, 1, 2, 3, 4, 5, 3, false},
                                    0,
                                    PIN_UNASSIGNED,
                                    2.0f,
                                    20,
                                    NO_TOUCH,
                                    NO_FRONTLIGHT,
                                    NO_AUDIO,
                                    NO_LEDS,
                                    NO_FLIP,
                                    NO_SDMMC,
                                    NO_GAUGE,
                                    NO_MIC,
                                    NO_SENSORS,
                                    1.0f,
                                    // GPIO13 gates the battery MOSFET. Known units self-latch through a
                                    // pull once the power button bridges the rail, so firmware never had
                                    // to assert it — but at least one hardware revision in the field does
                                    // not self-latch and stays powered only while the button is held.
                                    // Asserting the latch is a no-op on self-latching units. Driving it
                                    // LOW is the battery power-off (see consumers' deep-sleep path).
                                    {13, PIN_UNASSIGNED}};

// --- Xteink X3 — ESP32-C3, UC8253 (792x528) ----------------------------------
// Same board/pinout as X4; differs only in panel controller + size. Selected at
// runtime (setDisplayX3) so one C3 binary drives both. Keeping it a real sibling
// profile means resolution comes from BoardProfile for X3 just like every other
// device — the panel driver never special-cases its own geometry.
constexpr BoardProfile XTEINK_X3 = {
    Board::XteinkX3,
    "xteink_x3",
    InputStyle::XteinkAdcLadder,
    DisplayController::UC8253,
    792,
    528,
    {8, 10, 21, 4, 5, 6, PIN_UNASSIGNED},
    XTEINK_DISPLAY_SPI_HZ,  // displaySpiHz: 10 MHz
    // powerEnable=GPIO13 = the X3 SD-rail power switch (active-high; HIGH at boot
    // powers the card, the sleep path drives it LOW). Confirmed by X3 factory-firmware
    // RE: setup() does digitalWrite(13,HIGH); every deep-sleep does digitalWrite(13,LOW).
    // Without declaring it, powerDownRailsForSleep() has no X3 SD enable to cut, so the
    // card stays powered through sleep -> battery drain. Shares the display SPI bus
    // (SCLK 8 / MOSI 10); MISO 7, CS 12. NOTE: X4 uses the same GPIO13 but keeps it as
    // power.latch0 (driven by the consumer's sleep path), so it is left unchanged.
    {PIN_UNASSIGNED, 7, PIN_UNASSIGNED, 12, 13, false, 0},
    {0, 1, 2, 3, 4, 5, 3, false},
    0,
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: GPIO20 is I2C SDA, not USB detection
    NO_TOUCH,
    NO_FRONTLIGHT,
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    {20, 0, 400000, 0x55, 0, 0, GaugeType::Bq27220, 650},  // BQ27220 fuel gauge (0x55) on SDA20/SCL0, 650 mAh cell; no charger IC
    NO_MIC,
    {20, 0, 400000, 0x68, 0, 0x6B, 0, RtcType::Ds3231, ImuType::Qmi8658}};

// --- Xteink X3 (UC8279d run) — ESP32-C3, UC8279d (792x528) -------------------
// Newer X3 production units swap the UC8253 for a UC8279d ("d_B" silicon; the
// TFT-module UltraChip BWR part driven in KW mode) on the same board, glass and
// pinout. Everything except the panel controller is inherited from XTEINK_X3;
// which sibling is running is fingerprinted at boot via the XteinkDetect
// display-controller probe (UC8279 VER/FLG readback). UC8279 serial write
// timing is also rated to 20 MHz ("Clock rate up to 20MHz").
constexpr BoardProfile XTEINK_X3_UC8279 = {
    Board::XteinkX3Uc8279,
    "xteink_x3_uc8279",
    InputStyle::XteinkAdcLadder,
    DisplayController::UC8279,
    792,
    528,
    {8, 10, 21, 4, 5, 6, PIN_UNASSIGNED},
    XTEINK_DISPLAY_SPI_HZ,  // displaySpiHz: 10 MHz
    {PIN_UNASSIGNED, 7, PIN_UNASSIGNED, 12, 13, false, 0},  // SD powerEnable=GPIO13 (active-high) — see XTEINK_X3
    {0, 1, 2, 3, 4, 5, 3, false},
    0,
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: GPIO20 is I2C SDA, not USB detection
    NO_TOUCH,
    NO_FRONTLIGHT,
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    {20, 0, 400000, 0x55, 0, 0, GaugeType::Bq27220, 650},
    NO_MIC,
    {20, 0, 400000, 0x68, 0, 0x6B, 0, RtcType::Ds3231, ImuType::Qmi8658}};

// --- M5Stack PaperColor — ESP32-S3, ED2208 color panel, M5PM1 PMIC -----------
constexpr BoardProfile M5STACK_PAPER_COLOR = {Board::M5StackPaperColor,
                                              "m5stack_papercolor",
                                              InputStyle::DigitalConfirmBackHold,
                                              DisplayController::ED2208,
                                              400,
                                              600,
                                              {15, 13, 44, 43, 12, 11, PIN_UNASSIGNED},
                                              0,  // displaySpiHz: 0 -> ED2208 driver default (4 MHz)
                                              {15, 14, 13, 47, PIN_UNASSIGNED, false, 0},
                                              {1, 1, PIN_UNASSIGNED, PIN_UNASSIGNED, 10, 9, 1, false},
                                              PIN_UNASSIGNED,
                                              PIN_UNASSIGNED,
                                              2.0f,
                                              PIN_UNASSIGNED,
                                              NO_TOUCH,
                                              NO_FRONTLIGHT,
                                              M5_PAPERCOLOR_AUDIO,
                                              M5_PAPERCOLOR_LEDS,
                                              NO_FLIP,
                                              NO_SDMMC,
                                              NO_GAUGE};

// --- M5Stack Paper Mono / PaperS3 — ESP32-S3, 800x480 SSD1677 --------------
// EPD power/reset and the microSD rail are switched by the on-board M5IOE1;
// their direct GPIO fields stay unassigned and the consumer board-support
// library supplies the corresponding hooks (see M5Ioe1.h for the pin map).

// Passive beeper switched by an NMOS from the 3V3_L2 core rail, gate on ESP
// GPIO42 — a plain LEDC tone pin for the Buzzer lib, no codec on board.
constexpr AudioConfig PAPER_MONO_AUDIO = {AudioOutput::None,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          true,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          PIN_UNASSIGNED,
                                          0,
                                          42};

// Frontlight: AW9967 boost LED driver whose CTRL input is the M5PM1's GPIO3
// routed to its PWM0 engine (5 kHz, 12-bit) — no ESP pin involved. The AW9967
// runs from the EPD rail, so it only lights while EPD power is on.
constexpr FrontlightConfig PAPER_MONO_FRONTLIGHT = {PIN_UNASSIGNED, 5000, 12, true, PIN_UNASSIGNED, true};

// One discrete RGB LED: red on the PM1's LED output, green/blue on IOE1
// IO8/IO9. LedManager's paperMonoDiscrete path drives it; colorOrder unused.
constexpr LedConfig PAPER_MONO_LEDS = {PIN_UNASSIGNED, 1, LedColorOrder::RGB, false, true};

// PDM MEMS mic on CLK=GPIO45 / DATA=GPIO46. Its power rail is IOE1 IO12, not
// an ESP GPIO — the consumer's board bring-up raises it (m5ioe1::PIN_MIC_POWER)
// before capture; `enable` stays unassigned.
constexpr MicConfig PAPER_MONO_MIC = {MicInput::Pdm, 45, 46, PIN_UNASSIGNED, true};

constexpr BoardProfile PAPER_MONO = {
    Board::PaperMono,
    "m5stack_paper_mono",
    InputStyle::DigitalTwoButton,
    DisplayController::SSD1677,
    800,
    480,
    {15, 14, 16, 17, PIN_UNASSIGNED, 18, PIN_UNASSIGNED},
    20000000,
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, false, 0},
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 2, 3, PIN_UNASSIGNED, false},
    PIN_UNASSIGNED,
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,
    // FT6336 is register-compatible with the FT5x06 family. It reports a
    // portrait 480x800 frame, so swap it into the panel-native 800x480 frame.
    // Paper Mono's EPD source is rotated 180 degrees by the board profile;
    // flip the post-swap Y axis so touch follows the displayed framebuffer.
    {TouchController::Ft5x06, 47, 48, 4, PIN_UNASSIGNED, 0x38, 0, 799, 0, 479, false, 0, true, false, PIN_UNASSIGNED,
     true, false, true},
    PAPER_MONO_FRONTLIGHT,
    PAPER_MONO_AUDIO,
    PAPER_MONO_LEDS,
    ROTATE_180,
    {13, 12, 11, 10, 9, 8, 4},
    NO_GAUGE,
    PAPER_MONO_MIC,
    // RX8130CE RTC at 0x32 and BMI270 IMU at 0x68 share the internal bus with
    // the PM1, IOE1 and touch. The BMI270 sits rotated 180° against the
    // X3-frame convention, so both tilt axes are flipped. Its INT1 reaches the
    // PM1's GPIO4, not an ESP pin; it is not used here.
    {47, 48, 100000, 0x32, 0, 0x68, 0, RtcType::Rx8130, ImuType::Bmi270, false, true, true},
    1.0f,  // uiScale: unchanged (was the struct default)
    {},    // power: none
    0,     // displayControllerVariant
    // Bezel overlap: the recessed panel swallows an edge-hugging scroll
    // indicator on the sides. 7px sides as a starting value (mirroring the
    // X4 Pro's tuned inset) — adjust after on-device measurement.
    {9, 7, 3, 7}};

// --- Murphy M3 (CrowPanel 3.7") — UC8253, CHSC6x touch, PWM frontlight --------
constexpr BoardProfile MURPHY_M3 = {
    Board::MurphyM3,
    "murphy_m3",
    InputStyle::DigitalFiveKey,
    DisplayController::UC8253,
    // Framebuffer is landscape 416x240: the panel is a 240x416 controller held
    // rotated 90°, and the Murphy driver rotates each plane into controller RAM.
    416,
    240,
    {4, 3, 5, 6, 7, 8, PIN_UNASSIGNED},
    0,  // displaySpiHz: 0 -> Murphy UC8253 driver default (4 MHz)
    {39, 13, 40, 10, PIN_UNASSIGNED, true, 0},
    {PIN_UNASSIGNED, 0, PIN_UNASSIGNED, PIN_UNASSIGNED, 1, 2, 0, false},
    9,               // batteryAdc: stock firmware samples analogRead(9) for battery voltage
    PIN_UNASSIGNED,  // batteryChargeStatus: not identified
    3.030303f,       // stock firmware scales ADC by 0.0016 / 0.33, implying a 1:0.33 divider
    PIN_UNASSIGNED,
    {TouchController::Chsc6x, 13, 12, 44, 45, 0x2e, 24, 224, 24, 398, false, 0, true, false},
    {48, 25000, 10, true},
    // NOTE: the SPI SD pin guess above (39/13/40) predates the OEM firmware
    // audio recovery and conflicts with the proven I2S pins (39/40/41/42) and
    // shared I2C (13). Audio is the verified owner of those pins.
    MURPHY_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    NO_GAUGE};

// --- Murphy M4 — ESP32-S3R8, SSD1677 (480x800 portrait), FT6336U touch, dual frontlight ---
// Touch wiring below follows the CrossPoint-derived Murphy Reader v1.2.16
// implementation recovered from its ESP-IDF image. GPIO10 is the independent
// SD power gate and GPIO4 is the display clock; neither is part of touch I2C.
// Confirmed pins: display MOSI=3 SCK=4 CS=5 DC=6 RST=7 BUSY=8, SD CLK=16 CMD=15
// D0=17 D1=18 D2=11 D3=14 power=10(active LOW), touch SDA=10 SCL=4 INT=44 power=45(active LOW).
constexpr BoardProfile MURPHY_M4 = {
    Board::MurphyM4,
    "murphy_m4",
    InputStyle::DigitalFiveKey,
    DisplayController::SSD1677,
    // The GDEQ0426T82 panel has 800 source lines and 480 gate lines — landscape
    // regardless of physical housing orientation. SSD1677 gate count = height-1 =
    // 479, matching the factory firmware. The M4 physically mounts this landscape
    // panel in a portrait housing; a software rotation will be added later.
    800,
    480,
    // SSD1677 SPI: SCLK=4 (shared with I2C SCL), MOSI=3, CS=5, DC=6, RST=7, BUSY=8
    {4, 3, 5, 6, 7, 8, PIN_UNASSIGNED},
    20000000,  // 20 MHz — conservative start; SSD1677 supports up to 40 MHz
    // SD power via GPIO10 active-LOW. SPI pins unused; SDMMC wiring below.
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 10, false, 0, false},
    // {back, confirm, left, right, up, down, power, powerActiveHigh}
    // top=GPIO1(up/prev), middle=GPIO2(down/next), bottom=GPIO0(confirm+power shared, same as M3)
    {PIN_UNASSIGNED, 0, PIN_UNASSIGNED, PIN_UNASSIGNED, 1, 2, 0, false},
    9,               // battery ADC, measured with a 2:1 divider on hardware
    PIN_UNASSIGNED,  // batteryChargeStatus
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: native USB, no dedicated detect GPIO
    // Murphy Reader v1.2.16: SDA=GPIO13, SCL=GPIO12, address=0x2E.
    // INT=44 (active LOW), touch power=GPIO45 (active LOW, PMOS)
    // Physical sensor is portrait (X:0-479, Y:0-799), landscape panel: swapXY=true.
    // {ctrl,sda,scl,irq,rst,addr,minX,maxX,minY,maxY,synthConfirm,altAddr,irqActiveLow,gt911Byte0,
    //  powerEnable,swapXY,flipX,flipY,hasHomeKey,powerEnableActiveHigh}
    {TouchController::Ft6336u,
     13,
     12,
     44,
     7,
     0x2E,
     0,
     799,
     0,
     479,
     false,
     0,
     true,
     false,
     45,
     true,
     false,
     true,
     false,
     false},
    // Dual-channel frontlight: cool=GPIO47, warm=GPIO48, 25 kHz / 10-bit PWM, active-HIGH
    {47, 25000, 10, true, 48},
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    // 4-bit SDMMC: CLK=16, CMD=15, D0=17, D1=18, D2=11, D3=14
    {16, 15, 17, 18, 11, 14, 4},
    NO_GAUGE,
    NO_MIC,
    NO_SENSORS,
    1.2f,  // uiScale: touch device
};

// --- de-link (X4-class GDEQ0426T82 panel on ESP32-S3) — SSD1677 + frontlight ---
// Reuses the SSD1677 driver (same controller/panel as X4); differs at the board
// level: S3 MCU, SDMMC SD, warm/cool PWM frontlight.
//
// Orientation: this profile ships NO_FLIP (X4 orientation). A board that mounts
// the panel rotated sets `ROTATE_180` (or a mirror) here, and the SSD1677 driver
// applies it in hardware (mirrorX via RAM addressing, mirrorY via gate scan). Any
// board injects its own mount transform the same way.
constexpr BoardProfile DE_LINK = {Board::DeLink,
                                  "de_link",
                                  InputStyle::XteinkAdcLadder,
                                  DisplayController::SSD1677,
                                  800,
                                  480,
                                  {8, 10, 21, 4, 5, 6, PIN_UNASSIGNED},
                                  0,  // displaySpiHz: SSD1677 default (20 MHz)
                                  // SD on de-link is 4-bit SDMMC. SdFat can't drive SDIO, so SDCardManager
                                  // mounts an FsVolume on a native esp-idf SDMMC block device (FREEINK_SD_SDMMC);
                                  // the wiring is in the sdmmc field below. These SPI sd pins are unused.
                                  {39, 38, 40, 41, PIN_UNASSIGNED, true, 0},
                                  {0, 1, 2, 3, 4, 5, 3, true},  // power button active-HIGH (INPUT_PULLDOWN) on de-link
                                  4,                            // batteryAdc GPIO4
                                  PIN_UNASSIGNED,
                                  2.0f,
                                  PIN_UNASSIGNED,
                                  NO_TOUCH,
                                  // Primary brightness PWM (GPIO5). Warm/cool/rail/fault pins (GPIO6/7/17/18)
                                  // are not driven.
                                  {5, 20000, 8, true},
                                  NO_AUDIO,
                                  NO_LEDS,
                                  NO_FLIP,
                                  {39, 40, 38, 48, 42, 41, 4},  // SDMMC 4-bit: CLK39 CMD40 D0=38 D1=48 D2=42 D3=41
                                  NO_GAUGE};

// --- LilyGo T5 S3 4.7" (ED047TC1 raw-parallel EPD) — ESP32-S3 -----------------
// 960x540 16-gray raw parallel panel driven via LovyanGFX (FREEINK_DRIVER_LGFX_EPD);
// the panel can't power up without the board's PMIC (TPS65185) + PCA9535 expander
// sequence, which the board injects through LgfxEpdConfig::power (see the LilyGo
// support doc). Geometry is the physical/native landscape scan size; app-level
// orientation handles rotated reader layouts. Display + GT911 touch + PWM backlight + the I2C fuel gauge
// (BQ27220/BQ25896) are wired here. The user button (behind the PCA9535 expander),
// PCF85063 RTC, and LoRa/GPS remain board-support — see docs/lilygo-t5s3-support.md.
constexpr BoardProfile LILYGO_T5S3 = {
    Board::LilyGoT5S3,
    "lilygo_t5s3",
    InputStyle::DigitalButtons,  // only BOOT (GPIO0) is a direct GPIO; the user
                                 // button is behind the PCA9535 expander (board-support)
    DisplayController::LgfxEpd,
    960,
    540,
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED,
     PIN_UNASSIGNED},                            // no SPI display pins: parallel bus lives in LgfxEpdConfig
    0,                                           // displaySpiHz n/a (external bus)
    {14, 21, 13, 12, PIN_UNASSIGNED, false, 0},  // SD over SPI: SCLK14 MISO21 MOSI13 CS12
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0,
     false},         // power=BOOT (GPIO0), active-low
    PIN_UNASSIGNED,  // batteryAdc: none — uses the I2C fuel gauge below
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,
    LILYGO_T5_PRO_GT911,  // GT911 touch (SDA39 SCL40 INT3 RST9, 0x5D, portrait sensor -> landscape panel)
    {11, 5000, 8, true},  // backlight: BL_EN GPIO11, PWM 5 kHz / 8-bit, active-high
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    // BQ27220 gauge (0x55) + BQ25896 charger (0x6B) on SDA39/SCL40, 1500 mAh cell.
    {39, 40, 400000, 0x55, 0x6B, 0, GaugeType::Bq27220, 1500},
    NO_MIC,
    // Battery-backed RTC on the shared main I2C bus. The vendor schematic
    // (hardware/T5 E-paper S3 Pro V1.0 24-12-24.pdf, page 3 / U3) shows a
    // PCF8563TS at 0x51; the README's product table says PCF85063, and the
    // vendor's own docs/pinmap.md notes say to prefer the schematic and the
    // mounted part. Was NO_SENSORS, so the board kept time in software and lost
    // it whenever power was actually cut rather than merely deep-slept.
    {39, 40, 400000, 0x51, 0, 0, 0, RtcType::Pcf8563, ImuType::None},
    1.2f,  // uiScale: 4.7" 960x540 touch (~234 PPI) — finger-sized chrome, like Sticky
    // Power latch: main-power MOSFET on GPIO2, driven HIGH first thing in boot
    // via holdPowerRails() or the board powers off when USB is unplugged.
    {2},
    0,  // displayControllerVariant: not probed on this panel
    // Bezel: this case sits closer over the glass at the sides than the X4's, so
    // the default 3px leaves the first and last characters of a line hard to
    // read. Measured by eye on hardware in two passes (3 -> 6 -> 8); top/bottom
    // are correct at the defaults. Compare the X4 Pro's 7px sides.
    {9, 8, 3, 8}};

// --- M5Paper v1.1 4.7" (ED047TC1 behind an IT8951E controller) — ESP32 --------
// 540x960 16-gray panel driven through an IT8951E timing controller over SPI
// (MOSI12 MISO13 SCLK14 CS15, HRDY/busy GPIO27, EPD power-enable GPIO23). The
// framebuffer is landscape 960x540 (byte-aligned; 540 is not a multiple of 8) and
// the IT8951 driver rotates it onto the portrait panel — the rotation is an
// injectable driver-config field, so a board that mounts the panel differently
// flips it without code changes. GT911 touch (I2C SDA21/SCL22, INT36) is reused
// from InputManager. Battery is read on the GPIO35 ADC. The 3-position rotary
// switch maps push=CONFIRM(38), left(39), right(37).
//
// System note: M5Paper latches its own power through a MOSFET on GPIO2 — it must
// be driven HIGH at boot or the device powers off the moment USB is unplugged.
// The profile's power.latch0 carries it, asserted by holdPowerRails() (call it
// first thing in setup(), like the Sticky). EXT power (GPIO5) and EPD power
// (GPIO23) gate the peripheral and panel rails; the IT8951 driver asserts GPIO23
// (the EPD rail) itself.
constexpr BoardProfile M5PAPER_V11 = {
    Board::M5PaperV11,
    "m5paper_v11",
    InputStyle::DigitalButtons,
    DisplayController::IT8951,
    960,  // landscape framebuffer (byte-aligned); driver rotates onto the 540x960 panel
    540,
    {14, 12, 15, PIN_UNASSIGNED, PIN_UNASSIGNED, 27, 23},  // SCLK14 MOSI12 CS15, no DC/RST, HRDY27, EPD_PWR_EN23
    0,                                                     // displaySpiHz: 0 -> IT8951 driver default (10 MHz)
    {14, 13, 12, 4, PIN_UNASSIGNED, false, 20000000},      // SD shares the SPI bus: SCLK14 MISO13 MOSI12, CS4. 20 MHz
                                                           // (not the 40 MHz default): the bus is shared with the EPD,
                                                           // and 40 MHz gives SdFat READ_TIMEOUT on the CSD/data read.
    // Rotary wheel is M5Paper's only button input (3 positions: 37, push=38, 39,
    // active-low via external pull-ups). The two sides MUST drive page navigation —
    // CrossPoint's reader pages on BTN_UP/BTN_DOWN (the fixed side buttons), so
    // up=37, down=39 (matches the physical wheel orientation; direction is also
    // user-swappable in settings). The push (38) is CONFIRM and doubles as the
    // power/wake button: 38 is an RTC GPIO, so it's the ext1 deep-sleep wake source.
    // Back/Left/Right have no GPIO (only 3 wheel inputs) — M5Paper uses its GT911
    // touch for those. So confirm and power share pin 38 by design.
    {PIN_UNASSIGNED, 38, PIN_UNASSIGNED, PIN_UNASSIGNED, 37, 39, 38, false},
    35,  // batteryAdc GPIO35 (2:1 divider; pending hardware validation)
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,
    // GT911 touch, shared I2C SDA21/SCL22, INT36, 0x5D (alt 0x14), no reset GPIO.
    // The GT911 reports in the silicon's native PORTRAIT frame (540x960), but the IT8951
    // driver rotates the 960x540 framebuffer 90° onto that silicon, so the renderer + tap
    // pipeline (GfxRenderer::tapToLogical) work in the 960x540 FRAMEBUFFER frame. Align
    // touch to that frame like every other board (cf. Sticky): swapXY=true with rawMax in
    // FB-landscape order (959 x 539). Without the swap the tap normalizes over 540x960 while
    // tapToLogical scales by 960x540 — aspect/axis-swapped coords: the back corner still
    // roughly hits but mid-screen taps are way off (worst along the tall 960 axis).
    // flipY=true keeps the back gesture upright (silicon (0,0) = physical top-left, from the
    // working back-gesture corner); flipX=false (X was never mirrored).
    {TouchController::Gt911, 21, 22, 36, PIN_UNASSIGNED, 0x5D, 0, 959, 0, 539, false, 0x14, false,
     true,                                // gt911CoordsAtByte0: reports coords at byte 0 (no track-id) on M5Paper
     PIN_UNASSIGNED, true, false, true},  // powerEnable, swapXY=true, flipX=false, flipY=true
    NO_FRONTLIGHT,
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    NO_GAUGE,
    NO_MIC,
    NO_SENSORS,
    1.2f,  // uiScale: 4.7" 960x540 touch (~234 PPI) — finger-sized chrome, like Sticky
    // Power latch: main-power MOSFET on GPIO2, driven HIGH first thing in boot
    // via holdPowerRails() or the board powers off when USB is unplugged.
    {2}};

// --- M5Stack PaperS3 4.7" (ED047TC1 raw-parallel EPD) — ESP32-S3 ---------------
// The S3 successor to M5Paper v1.1: the same 960x540 16-gray ED047TC1 glass, but
// with NO IT8951 — the S3 drives the panel directly over the 8-bit parallel bus,
// exactly the LilyGo T5 S3 display class, so it shares FREEINK_DRIVER_LGFX_EPD
// (LovyanGFX Panel_EPD/Bus_EPD via m5stack/M5GFX). Unlike the LilyGo there is no
// PMIC/expander: the EPD rails are plain GPIOs (OE=45, PWR=46) that Bus_EPD's
// stock power sequence drives itself, so the board's LgfxEpdConfig
// (m5PaperS3LgfxConfig, libs/hardware/BoardPaperS3) carries real pins and no
// power hooks. Pin map cross-checked M5GFX autodetect (board_M5PaperS3) +
// M5Unified + the official docs; where the docs pinmap disagrees (it labels G45
// "PWR" and omits G16/G46), M5GFX — the working vendor driver — wins.
//
// Inputs: there are NO firmware-readable buttons. The single side button feeds
// the PMS150G power-latch chip (press = on, 2 s hold = hard off), so paging and
// all navigation MUST come from the GT911 touch (tap zones/gestures are firmware
// policy). Power-off is not a latch release either: firmware pulses GPIO44
// (BoardPaperS3::powerOff()); there is no latch pin to hold.
//
// Pending hardware validation: panel rotation (M5GFX defaults the device to
// portrait via offset_rotation=3; this profile keeps the SDK's native-landscape
// convention with rotation 0 in the LgfxEpdConfig), touch flipX/flipY +
// gt911CoordsAtByte0 (no RST wired -> self-configured, like M5Paper v1.1), and
// the battery divider. IMU is a BMI270 at 0x68 on the internal bus — not a
// supported ImuType yet, so it is left out of sensors.
constexpr BoardProfile M5PAPER_S3 = {
    Board::M5PaperS3,
    "m5paper_s3",
    InputStyle::DigitalButtons,  // vacuous: no GPIO buttons exist (see note above)
    DisplayController::LgfxEpd,
    960,
    540,
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED,
     PIN_UNASSIGNED},                            // no SPI display pins: parallel bus lives in LgfxEpdConfig
    0,                                           // displaySpiHz n/a (external bus)
    {39, 40, 38, 47, PIN_UNASSIGNED, false, 0},  // SD over SPI: SCLK39 MISO40 MOSI38 CS47, no power gate
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED,
     PIN_UNASSIGNED, false},  // no GPIO buttons — touch-only navigation
    3,     // batteryAdc GPIO3 (ADC1_CH2)
    4,     // batteryChargeStatus GPIO4, LOW = charging (LGS4056H STAT)
    2.0f,  // divider 2:1 (M5Unified's _adc_ratio; pending hardware validation)
    5,     // usbDetect GPIO5, active-LOW: driven low while a cable is attached
    // GT911 on the internal I2C bus SDA41/SCL42 (shared with the BM8563 RTC +
    // BMI270 IMU), INT=GPIO48, no reset wired (self-loads its config), 0x5D alt
    // 0x14. Portrait digitizer (540x960) on the landscape panel -> swapXY, rawMax
    // in post-swap panel order; flips mirror the LilyGo/M5Paper defaults pending
    // corner-tap validation. NOTE: GPIO48 is not an RTC IO on the S3, so touch
    // cannot be a deep-sleep EXT wake source (light-sleep GPIO wake only).
    {TouchController::Gt911, 41, 42, 48, PIN_UNASSIGNED, 0x5D, 0, 959, 0, 539, false, 0x14, false,
     true,  // gt911CoordsAtByte0: no reset/config dance, like M5Paper v1.1 (pending validation)
     PIN_UNASSIGNED, true, false, true},  // powerEnable none, swapXY=true, flipX=false, flipY=true
    NO_FRONTLIGHT,     // e-paper, no frontlight (the GPIO0 status LED is board-support)
    M5_PAPERS3_AUDIO,  // no output codec; LEDC buzzer on GPIO21 (Buzzer lib)
    NO_LEDS,           // single PWM LED on GPIO0 is not an addressable strip — board-support
    NO_FLIP,
    NO_SDMMC,  // SD is SPI, not SDMMC
    NO_GAUGE,  // ADC battery (GPIO3 above), no I2C fuel gauge
    NO_MIC,
    // BM8563 RTC (PCF8563 register-compatible) at 0x51 on the internal bus
    // SDA41/SCL42, shared with the GT911 — bus 0 (Wire), like the X4 Pro's shared
    // touch/RTC bus. The RTC INT line feeds the PMS150G power latch (wake-from-off
    // via Rtc alarm), not an ESP32 GPIO. BMI270 IMU (0x68) unsupported — omitted.
    {41, 42, 400000, 0x51, 0, 0, 0, RtcType::Pcf8563, ImuType::None},
    1.2f,  // uiScale: 4.7" 960x540 touch (~234 PPI) — finger-sized chrome, like LilyGo/M5Paper
    {},     // power: no latch (PMS150G self-latches; off = GPIO44 pulse via BoardPaperS3)
    0,      // displayControllerVariant
    {},     // viewableInsets
    false,  // batteryChargeStatusActiveHigh: GPIO4 STAT is LOW = charging (LGS4056H)
    NO_I2C_FRONTLIGHT,
    {},     // haptic: none
    0,      // headerOffsetY
    0,      // cornerRadius: flat panel
    0,      // tabBarOffsetY
    100,    // tabBarHeightPct
    100,    // tabBarWidthPct
    0,      // wifiMaxTxPower: radio default
    false};  // usbDetectActiveHigh: GPIO5 is driven LOW while a cable is attached

// --- EEGO Reader A4 — ESP32-S3 N16R8, UC8279C (768x552) + GSLX680 touch -------
// CrossPoint fork device; pins/resolution/calibration from stock-firmware RE,
// none hardware-confirmed. See docs/eego-a4-support.md.
constexpr BoardProfile EEGO_A4 = {
    Board::EegoA4,
    "eego_a4",
    InputStyle::DigitalButtons,
    DisplayController::UC8279C,
    768,
    552,
    // GPIO6: display enable (HIGH) here, which units without the CW2015 need for
    // GPIO10 battery readings. SDCardManager reassigns it to SD power (active-low)
    // when the gauge answers. See docs/eego-a4-support.md.
    {42, 45, 21, 14, 13, 41, 6},
    20000000,
    // SD power enable: set at runtime (GPIO6, active-low) on units with the CW2015.
    {39, 40, 38, 47, PIN_UNASSIGNED, true, 20000000},
    // UP DOWN POWER. Power is active-HIGH (press drives 3V3) with a weak
    // external pull-down; INPUT_PULLDOWN required (InputManager honors the
    // polarity for pinMode). An internal pull-up leaves the pin mid-rail and
    // phantom-pressed.
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 5, 7, 8, true},
    10,      // batteryAdc: used when the CW2015 gauge below does not answer
    11,      // batteryChargeStatus
    1.559f,  // divider
    PIN_UNASSIGNED,
    // GSLX680: pollGslx680 maps the digitizer linearly to panel-native
    // x=0..767, y=0..551; this range then trims and rescales it, least-squares
    // fitted from hardware taps on known targets (residuals within ~7px).
    {TouchController::Gslx680, 2, 1, PIN_UNASSIGNED, 3, 0x40, 12, 779, 28, 553, false, 0, false, false,
     PIN_UNASSIGNED, false, false, false, true, true},  // powerEnable, swapXY, flipX, flipY, hasHomeKey, pwrEnActiveHigh
    // The frontlight is an LM3630A driven via the i2cFrontlight field below, not
    // this LEDC/PWM FrontlightConfig — the frontlit variant's light is I2C only.
    NO_FRONTLIGHT,
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    // CW2015 fuel gauge at 0x62 on the shared touch/RTC bus. Stock V1.0.3 probes it at
    // boot and falls back to the GPIO10 ADC when it is absent; BatteryMonitor does the same.
    {2, 1, 400000, 0x62, 0, 0, GaugeType::Cw2015},
    NO_MIC,
    {2, 1, 400000, 0x51, 0, 0, 0, RtcType::Pcf8563, ImuType::None},  // PCF8563 on the shared touch bus
    1.2f,
    {4},  // power latch GPIO4
    0,    // displayControllerVariant (UC8279C, not probed)
    // Straight-edge clearance; the rounded corners are cornerRadius below.
    // {top, right, bottom, left}
    {24, 8, 16, 8},
    // Charger STAT GPIO11 is driven HIGH while charging, like the X4 Pro
    // (hardware verified: with the active-low default the charging indicator
    // lit only when USB was unplugged).
    true,
    // LM3630A on the shared I2C bus (SDA2/SCL1), enable GPIO12.
    // Probed at runtime: some retail A4 units have no frontlight.
    {I2cFrontlightController::Lm3630a, 2, 1, 400000, 0x36, 12},
    {},  // haptic: none
    6,    // headerOffsetY: header band top edge 6px lower
    24,   // cornerRadius
    8,    // tabBarOffsetY
    80,   // tabBarHeightPct
    80,   // tabBarWidthPct
    60,    // wifiMaxTxPower: 15 dBm, the cap stock V1.0.3 applies
    true,  // usbDetectActiveHigh: default (no USB detect pin)
    6,     // statusBarOffsetY
    40};   // bottomCornerRadius

static_assert(EEGO_A4.displayWidth / 8 * EEGO_A4.displayHeight == 52992,
              "EEGO A4 framebuffer must be 52,992 bytes (768/8 x 552)");

// --- Sticky (Seeed Sticky) — ESP32-S3R8, SSD1677 + GT911 touch ---------------
// 3.97" 800x480 B/W e-paper on a 24-pin FPC, controller confirmed SSD1677 by the
// vendor peripheral demo (pin_config.h: "E-paper SSD1677 (SPI)") — same driver,
// controller, and resolution as X4/de-link; its GDR/RESE/BS1 + dual VSH1/VSH2 +
// external VGH/VGL/VSL/VCOM charge pump is the SSD1677 reference circuit.
// Capacitive GT911 touch on its own I2C bus, MicroSD over SPI (shared display
// bus), BQ27220 fuel gauge, PDM mic + buzzer. Pins are triple-sourced (V01
// schematic 2026-06-05 + porting spec + vendor demo pin_config.h).
//
// Pending hardware validation:
//   * orientation — panel mount transform unknown; ships NO_FLIP (set ROTATE_180/
//     a mirror here once the reader's "up" is confirmed on a unit).
//   * MicroSD shares the display SPI bus; the vendor demo doesn't exercise SD, so
//     bus-sharing / CS arbitration with the panel needs a hardware check.
//   * PDM mic pins (19/20/38) are from the schematic/spec; no vendor demo uses the
//     mic, so they're unconfirmed in code.
constexpr BoardProfile STICKY = {
    Board::Sticky,
    "sticky",
    InputStyle::DigitalConfirmPowerHold,  // shared OK/PWR: click confirms, hold sleeps
    DisplayController::SSD1677,
    800,
    480,
    {13, 14, 15, 16, 17, 18, 47},  // SCK13 MOSI(SDI)14 CS15 DC16 RST17 BUSY18, EP_PWR_EN47
    0,  // displaySpiHz: 0 -> SSD1677 driver default (20 MHz). The vendor peripheral demo clocks it
        // at a conservative 10 MHz; if the SD-shared bus proves flaky on hardware, pin this to 10000000.
    // SD over SPI, sharing the display's SPI bus: SCLK13 / MOSI14 / MISO12 (the
    // vendor demo's pin_config.h confirms these as the EPD bus pins), SD_CS8,
    // SD_PWR_EN10. SD bus-sharing is inferred (the demo doesn't exercise SD) —
    // verify CS/transactions don't collide with the panel on hardware.
    {13, 12, 14, 8, 10, false, 0},
    // up5 down6; OK/confirm == power button GPIO4 (vendor demo: PIN_BTN_OK = PIN_POWER_BTN).
    // back/left/right come from touch. Active-low (10K pull-ups to VDD_3V3, button to GND).
    {PIN_UNASSIGNED, 4, PIN_UNASSIGNED, PIN_UNASSIGNED, 5, 6, 4, false},
    PIN_UNASSIGNED,  // batteryAdc: none — uses the I2C fuel gauge below
    40,              // batteryChargeStatus: CHARGE_STATE GPIO40 (from BQ25616)
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: PWR_IN_VOLT (GPIO9 ADC) is board-support, not a digital detect
    // GT911 touch on its own I2C bus (SDA3 SCL2 INT21 RST41, 0x5D alt 0x14). GT911
    // reports pixel coords, so raw range == panel size; standard datasheet frame
    // layout (RST wired -> reset/config dance runs, track-id present).
    // gt911CoordsAtByte0=true: this panel's GT911 reports coords at byte 0 (no
    // track-id), like M5Paper — confirmed by raw point dumps during bring-up.
    // Portrait digitizer on a landscape panel: swapXY + flip both maps the sensor
    // frame onto the panel-native frame (confirmed by corner + menu bring-up taps).
    // rawMax* are the panel axes (post-swap). powerEnable=GPIO42 (TOUCH_EN).
    {TouchController::Gt911, 3, 2, 21, 41, 0x5D, 0, 799, 0, 479, false, 0x14, false, true, 42, true, true, true},
    NO_FRONTLIGHT,  // e-paper, no frontlight (charge LED is board-support)
    STICKY_AUDIO,   // no output codec; LEDC buzzer on GPIO48 (Buzzer lib). PDM mic is separate (mic field)
    NO_LEDS,        // charge-state LED is charger-driven, not an addressable strip
    NO_FLIP,        // mount orientation pending validation; see note above
    NO_SDMMC,       // SD is SPI, not 4-bit SDMMC
    // BQ27220 fuel gauge at 0x55 on the BFG/MISC I2C bus: SDA=GPIO1, SCL=GPIO0.
    // NOTE: GPIO0 is an ESP32-S3 strapping pin — the board init must not leave a
    // pull state that corrupts boot mode. No I2C charger (BQ25616 status is GPIO40).
    // Bus 1 (Wire1): the GT911 touch above owns Wire (SDA3/SCL2); the gauge is on a
    // separate physical bus, so it gets the second I2C controller to avoid a clash.
    {1, 0, 400000, 0x55, 0, 1},
    // Microphone: PDM mic (MSM261DDB020) — PDM_CLK GPIO19, PDM_DATA GPIO20, mic
    // power/enable (PDM_EN) GPIO38 (active-high via a load switch).
    {MicInput::Pdm, 19, 20, 38, true},
    // Sensors on the shared sensor I2C bus (SDA1/SCL0, same as the fuel gauge):
    // PCF8563 RTC (0x51), SHT40 temp/humidity (0x44), LSM6DS3TR-C IMU (0x6A).
    // imuSwapXY: the IMU sits 90° rotated vs the X3-frame convention — field
    // report: left/right tilt gestures landed on the up/down axis. Flip signs
    // pending hardware validation of gesture direction.
    {1, 0, 400000, 0x51, 0x44, 0x6A, 1, RtcType::Pcf8563, ImuType::Lsm6ds3, true},
    1.2f,  // uiScale: touch device, 3.97" 800x480 — bump chrome to finger size
    // Power latch: PWR_HOLD GPIO45 + PWR_LOCK GPIO46, driven HIGH first thing in
    // boot (the vendor demo's first init step) — see holdPowerRails().
    // chargeEnable: EN_BAT_CHGn GPIO39 -> BQ25616 /CE, active-low (confirmed by
    // Seeed's firmware team; native firmware drives it). Without it the pin's
    // JTAG reset-default pull-up disables charging the whole time we're awake
    // (~0.06 A USB input awake vs ~0.5 A once sleep isolates the pad).
    {45, 46, 39, false}};

// --- Waveshare ESP32-S3-ePaper-3.97 — ESP32-S3-WROOM-1-N16R8, SSD1677 800x480 --
// Pins come from the vendor demo sources (waveshareteam/ESP32-S3-ePaper-3.97):
// Arduino/examples DEV_Config.h + 05_SD_Test, and ESP-IDF/08_.../components
// (epaper_port, sdcard_bsp, button_bsp, user_config.h).
//
// The panel is the same SSD1677 800x480 class as the X4 / Sticky, and the vendor
// bring-up is byte-identical to Sticky's (booster AE C7 C3 C0 80, scan 0x02, data
// entry 0x01, update sequences 0xF7 full / 0xFF partial), so the driver reuses
// ssd1677StickyConfig().
//
// The EPD rail is NOT a GPIO: it hangs off the AXP2101 PMIC's ALDO3, and the same
// PMIC is the battery gauge and the power button. Axp2101.h owns that bus; EpdBus
// and BatteryMonitor call into it.
//
// Buttons: three side keys (UP 4 / OK 5 / DOWN 6) plus BOOT (GPIO0), all
// active-low. BOOT doubles as Back and as the deep-sleep wake pin — hold it to
// sleep, press it to wake. The PMIC's own PWRKEY still does the hardware 1 s
// power-on / 4 s power-off; firmware never sees it.
//
// Hardware-confirmed on a unit, reading an EPUB end to end: panel bring-up through
// the PMIC rail, NO_FLIP orientation, PCF85063 RTC, 4-bit SDMMC, buttons, and BOOT
// waking the board out of deep sleep. The 20 MHz SPI clock stays: page-turn time is
// panel waveform (407 ms) + gray display (226 ms) against 24 ms of SPI, so the
// a 40 MHz clock would buy ~10 ms of 910. PENDING: the reused Sticky grayscale LUT.
constexpr BoardProfile WS_EPAPER_397 = {
    Board::WsEpaper397,
    "ws397",
    InputStyle::DigitalButtons,
    DisplayController::SSD1677,
    800,
    480,
    // SCK11 MOSI12 CS10 DC9 RST46 BUSY3; no power-enable GPIO (ALDO3, see above).
    {11, 12, 10, 9, 46, 3, PIN_UNASSIGNED},
    20000000,  // displaySpiHz: the vendor demo's 20 MHz (same as the SSD1677 default)
    // SD is 4-bit SDMMC (sdmmc field below); these SPI pins are unused.
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, false, 0},
    // back=BOOT(0), confirm=OK(5), no left/right, up=4, down=6. BOOT is also the
    // power key (hold to sleep, press to wake) — it is the pin the vendor demo
    // arms as its deep-sleep wake source. All active-low.
    //
    // GPIO38 is NOT a button: it is the AXP2101's active-low interrupt output,
    // which sits LOW for as long as any PMIC interrupt is pending. Mapping it as
    // a key reads as one held down forever. The case-labelled PWR key has not
    // been located yet — see docs/waveshare-epaper-397-support.md.
    {0, 5, PIN_UNASSIGNED, PIN_UNASSIGNED, 4, 6, 0, false},
    PIN_UNASSIGNED,  // batteryAdc: none — the AXP2101 reports SoC over I2C
    PIN_UNASSIGNED,  // batteryChargeStatus: PMIC register, not a pin
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: PMIC VBUS status, not a pin
    NO_TOUCH,
    NO_FRONTLIGHT,
    NO_AUDIO,  // ES8311 codec + NS4150B amp are wired but unused by the reader
    NO_LEDS,
    NO_FLIP,
    {16, 17, 15, 7, 8, 18, 4},  // SDMMC 4-bit: CLK16 CMD17 D0=15 D1=7 D2=8 D3=18
    // AXP2101 PMIC at 0x34 on the board's single I2C bus (SDA41/SCL42), read as a
    // fuel gauge (percent + VBAT + charge state).
    {41, 42, 400000, 0x34, 0, 0, GaugeType::Axp2101},
    {MicInput::None, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, true},
    // Same I2C bus: PCF85063 RTC (0x51) and QMI8658 IMU (0x6B, probed 0x6A too).
    // The SHTC3 (0x70) has no EnvironmentSensor backend yet, so it stays 0.
    {41, 42, 400000, 0x51, 0, 0x6B, 0, RtcType::Pcf85063, ImuType::Qmi8658}};

// Metalio E-Ink 4: pin mapping follows metalio-hw-test v2.0.51 config.h.
// The supplied GPIO workbook reverses DC/RST; see docs/metalio-eink4-support.md.
constexpr BoardProfile METALIO_EINK4 = {
    Board::MetalioEInk4, "metalio_eink4", InputStyle::DigitalButtons,
    DisplayController::SSD1677, 800, 480,
    {14, 8, 45, 13, 18, 9, PIN_UNASSIGNED}, 10000000,
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, false, 0},
    // BOOT = confirm; volume +/- on TCA9555 become up/down in InputManager.
    {PIN_UNASSIGNED, 0, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 3, false},
    PIN_UNASSIGNED, PIN_UNASSIGNED, 2.0f, PIN_UNASSIGNED,
    // Portrait digitizer -> native landscape: x=rawY, y=479-rawX.
    {TouchController::Cst816s, 41, 42, 1, PIN_UNASSIGNED, 0x15,
     0, 799, 0, 479, false, 0, true, false, PIN_UNASSIGNED, true, false, true, true},
    NO_FRONTLIGHT,
    {AudioOutput::MetalioModule, 6, 43, 7, PIN_UNASSIGNED, PIN_UNASSIGNED, true,
     PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0, PIN_UNASSIGNED},
    NO_LEDS, NO_FLIP,
    // GPIO46 is input-only DAT3, unused in 1-bit mode; requires board pull-up.
    {38, 40, 39, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 1},
    {41, 42, 400000, 0x55, 0},
    {MicInput::MetalioModule, 6, 17, PIN_UNASSIGNED, true},
    {41, 42, 400000, 0x51, 0, 0x19, 0, RtcType::Pcf8563, ImuType::Sc7a20h}, 1.25f,
    {}, 0, {}, false, NO_I2C_FRONTLIGHT, {44, true, 20000}};

// --- Onyx Picco / BOOX Tiles — ESP32-S3 (16MB flash, 8MB octal PSRAM), SSD1677/2677 ---
// Ultra-compact 3.97" 800x480 mono e-reader. Everything below was recovered from
// the retail firmware (build 2621) by reverse-engineering, NOT from vendor sources
// or a datasheet.
//
// Confirmed (high confidence): the display bus, 4-bit SDMMC card, the shared I2C
// bus, and the power/wake button.
//
// Pending hardware validation / deeper RE (shipped conservatively here):
//   * Buttons — up=21 / down=9 confirmed on hardware; GPIO5's role is not.
//   * Frontlight — it's a 2-channel warm/cool I2C LED driver @0x38 (not PWM, not
//     the LM3630A the I2cFrontlight backend supports) → NO_FRONTLIGHT until a
//     driver is added.
//   * Battery — ADC on GPIO1 (x2 divider) plus an SGM41562 charger @0x03 on the
//     shared I2C bus for charge state / USB power-good / ship mode (build 2912).
//   * Slide switch — GPIO6, INPUT_PULLUP, "on" = LOW (switch down), 5 ms debounce
//     in stock (build 2912).
//   * Orientation — panel is 800x480 native, device is mounted portrait; the
//     rotation is applied app-side, so the mount transform ships NO_FLIP.
constexpr BoardProfile PICCO = {
    Board::Picco,
    "picco",
    InputStyle::DigitalButtons,
    DisplayController::SSD1677,  // SSD1677/SSD2677 auto-detected by the driver over the bus
    800,
    480,
    // SCLK48 MOSI/SDA47 CS18 DC17 RST16 BUSY15; no MISO, no panel power-enable GPIO.
    // From the stock panel constructor (build 2912: CS=0x12, DC=0x11, RST=0x10,
    // BUSY=0x0F, SCLK=0x30, SDA=0x2F). Retail firmware bit-bangs these; the SDK
    // drives HW-SPI on the same pins via the GPIO matrix.
    {48, 47, 18, 17, 16, 15, PIN_UNASSIGNED},
    20000000,  // displaySpiHz: the stock firmware's SPI2 device clock (0x1312D00)
    // SD is 4-bit SDMMC (sdmmc field below); these SPI pins are unused. powerEnable =
    // GPIO0, an ACTIVE-LOW peripheral rail: stock's power-manager begin (FUN_420094f4)
    // drives it LOW at boot, and its deep-sleep path drives it HIGH (FUN_4200953c).
    // holdPowerRails() turns it on first thing (stock order: before RTC/IMU); the
    // SDMMC mount keeps it on without the X4 Pro-style power cycle, as stock does.
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0, false, 0, false, false},
    // Buttons: power/wake = GPIO2 (active-low, RTC ext0 wake source). Up = GPIO21 and
    // Down = GPIO9 (hardware-confirmed). GPIO5 is the remaining input from the stock
    // button constructor (2, 5, 21, 9); carried as confirm, physical role unconfirmed.
    // Slide switch on GPIO6.
    {PIN_UNASSIGNED, 5, PIN_UNASSIGNED, PIN_UNASSIGNED, 21, 9, 2, false, PIN_UNASSIGNED, 6},
    1,               // batteryAdc: GPIO1 (ADC1, 12 dB attenuation in stock)
    PIN_UNASSIGNED,  // batteryChargeStatus: no STAT pin; charge state comes from the SGM41562
    2.0f,
    PIN_UNASSIGNED,  // usbDetect
    // Capacitive touch (Parade TMA525C @ I2C 0x24 on the shared bus SDA7/SCL8, RST=10,
    // INT=11 active-low). Native digitizer is 480x800 portrait on the 800x480
    // landscape panel, so swapXY maps it to panel axes (like the Sticky).
    {TouchController::Tma525c, 7, 8, 11, 10, 0x24, 0, 799, 0, 479, false, 0, true, false, PIN_UNASSIGNED, true,
     false, true},  // swapXY; flipX=false; flipY=true (portrait horizontal was reversed on hardware)
    NO_FRONTLIGHT,   // no LEDC pins; the frontlight is the I2C driver in i2cFrontlight below
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,  // portrait rotation is app-side; mount transform pending validation
    // SDMMC 4-bit: CLK41 CMD42 D0=40 D1=39 D2=44 D3=43 (card-detect CD=38 is board-support).
    {41, 42, 40, 39, 44, 43, 4},
    // ADC battery (no fuel gauge) + SGM41562 charger @0x03 on the shared I2C bus.
    {7, 8, 400000, 0, 0x03, 0, GaugeType::Bq27220, 0, ChargerType::Sgm41562},
    NO_MIC,
    // Shared I2C bus SDA7/SCL8 @400k (same bus as touch 0x24 + frontlight 0x38):
    // BM8563/PCF8563-class RTC @0x51 and a QMI8658 6-axis IMU @0x6A. RE-confirmed in
    // build 2912 (RTC: 7-byte read from reg 0x02, VL-strip, BCD; IMU: probe 0x6A/0x6B/
    // 0x6D, WHO_AM_I reg0==0x05, CTRL init). {sda,scl,hz,rtcAddr,tempHum,imuAddr,bus,rtcType,imuType}
    {7, 8, 400000, 0x51, 0, 0x6A, 0, RtcType::Pcf8563, ImuType::Qmi8658},
    1.2f,   // uiScale: small 3.97" touch device — bump chrome toward finger size
    // power.latch0 = GPIO4: stock drives it HIGH at boot and gpio_hold_en()s it through
    // deep sleep (FUN_420094f4).
    {4},
    0,      // displayControllerVariant: not probed
    {},     // viewableInsets: none measured
    false,  // batteryChargeStatusActiveHigh
    // Frontlight: dual-channel warm/cool I2C LED driver @0x38 on the SHARED I2C bus
    // (SDA7/SCL8, same as touch), no separate enable GPIO. FrontlightManager's
    // PiccoDualLed backend drives it from the recovered 10x10x4 LUT.
    {I2cFrontlightController::PiccoDualLed, 7, 8, 400000, 0x38, PIN_UNASSIGNED}};

static_assert(PICCO.displayWidth / 8 * PICCO.displayHeight == 48000,
              "Picco framebuffer must be 48,000 bytes (800/8 x 480)");

// --- Seeed reTerminal E1001: ESP32-S3R8 (8 MB PSRAM, 32 MB flash), UC8179 7.5" 800x480 ---
// Pins CONFIRMED on retail units with a bring-up sketch, then in daily use by the MicroSlate
// firmware (3.0.x releases): full refresh 1.6 s; microSD over SPI (shared SCK7/MOSI9, MISO8, CS14,
// power-enable 16 HIGH); I2C0 SDA19/SCL20 has the SHT40 0x44 + PCF8563 0x51; I2C1 SDA39/SCL40 has the
// charger 0x6B; battery ADC GPIO1 (x2 divider, divider enable GPIO21 HIGH). Three active-low keys on
// GPIO3 / GPIO4 / GPIO5. No touch, no frontlight. Panel mount is NO_FLIP.
//   * The battery-divider enable is carried as a power "latch" (driven HIGH first thing in boot).
//   * Keys: DigitalConfirmPowerHold. GPIO3 (green) = confirm click / sleep hold, GPIO4 = up, GPIO5 = down.
//   * Not covered: the SHT40 (no EnvironmentSensor backend) and the charger on I2C1.
constexpr BoardProfile SEEED_E1001 = {
    Board::SeeedE1001,
    "seeed_e1001",
    InputStyle::DigitalConfirmPowerHold,  // green key: click confirms, hold sleeps (as on the Sticky)
    DisplayController::UC8179,
    800,
    480,
    // SCK7 MOSI9 CS10 DC11 RST12 BUSY13; the panel rail is always on.
    {7, 9, 10, 11, 12, 13, PIN_UNASSIGNED},
    4000000,  // displaySpiHz: probe-verified at 2 MHz; 4 MHz is the conservative first step up
    // SD over SPI, sharing SCK/MOSI with the panel: {sclk, miso, mosi, cs, powerEnable, separateSpi, spiHz}.
    {7, 8, 9, 14, 16, false, 10000000},
    // {back, confirm, left, right, up, down, power, powerActiveHigh}
    // Bench-verified pins: KEY0=GPIO3 (green) = confirm + power (click / hold), KEY1=GPIO4 up, KEY2=GPIO5 down.
    {PIN_UNASSIGNED, 3, PIN_UNASSIGNED, PIN_UNASSIGNED, 4, 5, 3, false},
    1,  // batteryAdc: GPIO1 through a 10k/10k divider
    PIN_UNASSIGNED,
    2.0f,
    PIN_UNASSIGNED,
    NO_TOUCH,
    NO_FRONTLIGHT,
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,
    NO_SDMMC,
    NO_GAUGE,
    NO_MIC,
    // I2C0 SDA19/SCL20: PCF8563 RTC (0x51); the SHT40 (0x44) has no backend here.
    {19, 20, 400000, 0x51, 0, 0, 0, RtcType::Pcf8563, ImuType::None},
    1.0f,  // uiScale: button/keyboard device
    // latch0 = GPIO21, the battery-divider enable: must be HIGH for the ADC reading to mean anything.
    {21, PIN_UNASSIGNED}};

// --- Xteink X4 Pro — ESP32-S3, 800x480 EPD + GT911 touch + warm/cold frontlight ---
// Recovered from the OEM flash dump (x4pro_flash_dump.bin); full evidence and confidence
// levels in docs/xteink-x4pro-support.md. This is a DISTINCT device from the C3
// `XTEINK_X4` above: the same display size, but an ESP32-S3 with 8 MB PSRAM, a
// GT911 capacitive digitizer, and a dual warm/cold color-temperature frontlight.
//
// Hardware-confirmed profile: display pins, GT911 pins/orientation, digital buttons,
// GPIO8/GPIO9 frontlight channels, 1-bit SDMMC with GPIO5 enable, BM8563 RTC, and
// CW2017 gauge. Panel mount orientation and USB/VBUS detection remain unconfirmed.
constexpr BoardProfile XTEINK_X4_PRO = {
    Board::XteinkX4Pro,
    "xteink_x4_pro",
    InputStyle::DigitalButtons,  // confirmed on hardware: plain active-low GPIO buttons, not the OEM ADC ladder
    DisplayController::SSD1677,
    800,
    480,
    // SSD1677 SPI — CONFIRMED ON HARDWARE via a raw bit-banged pin sweep (the panel
    // painted with these and only these): SCLK=12 MOSI=11 (write-only, no MISO)
    // CS=13 DC=18 RST=14 BUSY=6. Note vs the RE guesses: SCLK/MOSI are app0's order
    // (the app1 RE's 11/12 was backwards) and CS/DC are swapped from app0's 18/13.
    // The plain X4 OTP waveform develops the image — no custom LUT/voltages/PMIC
    // needed. GPIO1 also triggers a refresh when toggled (likely a panel power
    // enable), but the panel works without driving it, so powerEnable stays unset.
    {12, 11, 13, 18, 14, 6, PIN_UNASSIGNED},
    XTEINK_DISPLAY_SPI_HZ,  // displaySpiHz: 10 MHz across SSD1677/UC8179/UC8279 batches
    // SD is native SDMMC (see the sdmmc field below) — the card is silent to SPI-mode CMD0 on
    // hardware. This SPI SdPins entry is retained only for its powerEnable=GPIO5, the SD enable
    // used by the SDMMC mount path. GPIO5 is ACTIVE-LOW: SdmmcBlockDevice pulses it HIGH→LOW
    // before each mount attempt and runs the card with it held LOW (matching the OEM mountSD;
    // holding it HIGH breaks every block read with 0x107). The bus pins (SCLK41 MISO40 MOSI42
    // CS45) are the SPI view of the same slot and are unused now that busWidth!=0 routes through
    // the SDMMC block device. Trailing false = powerEnable is active-LOW, so the sleep path drives
    // GPIO5 HIGH to power the card down.
    {41, 40, 42, 45, 5, true, 0, false},
    // Digital buttons, confirmed on hardware (watch-up edge test): two physical nav keys —
    // Left=GPIO0, Right=GPIO7 — plus Power=GPIO3, all active-LOW (INPUT_PULLUP, no rail needed).
    // The two keys map to the reader's page pair (Up=prev / Down=next), so Left→up, Right→down;
    // back/confirm come from the GT911 (touch + the capacitive Home key). NOTE: GPIO0 is a boot
    // strap — fine as a button as long as it isn't held during reset.
    // {back, confirm, left, right, up, down, power, powerActiveHigh}
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0, 7, 3, false},
    PIN_UNASSIGNED,  // batteryAdc: monitoring exists ("Battery Meter"/"Low battery") but pin not isolated
    // Charger STAT on GPIO21, ACTIVE-HIGH (batteryChargeStatusActiveHigh at the
    // profile tail): stock's Cw2017PowerHal configures GPIO21 input/no-pull and
    // reports the raw level as "charging" (vtable slot 3 -> FUN_4214f67c;
    // gpio object configured pin=0x15 in board init FUN_4214eeb0). This is the
    // OEM battery-icon source — the CW2017 itself cannot observe charging.
    21,
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: USB-MSC/VBUS-detect present; GPIO10 is a candidate (unconfirmed)
    // GT911 touch on the SHARED I2C bus SDA39/SCL38 (with RTC 0x51 + CW2017 gauge 0x63), addr 0x5D
    // (alt 0x14), 400 kHz. CONFIRMED ON HARDWARE: **INT=GPIO10, RST=GPIO4** (a first RE had these
    // reversed), and the controller is on an **active-LOW power rail: GPIO2** (powerEnable=2,
    // powerEnableActiveHigh=false) — the GT911 stays unpowered/silent until GPIO2 is driven LOW
    // (GPIO1, power.latch0, must also be HIGH). Like the Sticky panel, the GT911 SELF-LOADS its
    // internal config on the standard reset dance — no host config upload needed. Mounted PORTRAIT
    // (reports X:0..480, Y:0..800) on the 800x480 landscape panel → swapXY=true; rawMax describe the
    // post-swap panel axes. Coords start at byte 0 of the 0x8150 read → gt911CoordsAtByte0=true.
    // irqActiveLow=true: the GT911 INT asserts LOW in the low-level hold mode the driver programs
    // for wake (FREEINK_GT911_INT_WAKE) and idles HIGH on its pull-up between report frames.
    // flipX/flipY pending a corner-tap test. {ctrl,sda,scl,irq,rst,addr,rawMinX,rawMaxX,rawMinY,rawMaxY,
    //  synthConfirm,altAddr,irqActiveLow,coordsAtByte0,powerEnable,swapXY,flipX,flipY,hasHomeKey,pwrActiveHigh}
    {TouchController::Gt911,
     39,
     38,
     10,
     4,
     0x5D,
     0,
     799,
     0,
     479,
     false,
     0x14,
     true,
     true,
     2,
     true,
     false,
     true,
     true,
     false},  // swapXY + flipY (confirmed by corner-tap); powerEnable=GPIO2 active-LOW; hasHomeKey
    // Frontlight: dual warm/cold LEDC PWM with color temperature (NVS lightWarmValue/
    // lightColdValue/lightCT/lightBri/lightOn). Recovered from the OEM LEDC init (IROM
    // 0x420a2130 → helper 0x420a20c0): two channels — GPIO8 on LEDC ch4 and GPIO9 on ch5 —
    // The original bring-up dump used 10 kHz; stock 7.0.8 passes 25 kHz / 10-bit to
    // the frontlight initializer on the same pins. Use that directly recovered value.
    // Both channels are active-HIGH (init drives the pin LOW = off, brightness raises
    // duty).
    // GPIO8 is the hardware-confirmed cool channel and GPIO9 the warm channel;
    // FrontlightManager mixes them for color-temperature control.
    {8, 25000, 10, true, 9},
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,  // panel mount transform pending hardware; native SSD1677 scan is 800x480 landscape
    // SD is native SDMMC, NOT SPI: the card the OEM reads is silent to SPI-mode CMD0.
    // CONFIRMED on hardware: 1-bit, slot 1, CLK=41 CMD=42 DAT0=40, internal pull-ups, 40 MHz.
    // D1/D2/D3 are UNUSED in 1-bit. Mounts reliably via SdmmcBlockDevice, which power-cycles
    // the GPIO5 enable (see the SPI SdPins powerEnable above) and validates a real sector-0
    // read per attempt. {clk,cmd,d0,d1,d2,d3,busWidth}
    {41, 42, 40, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 1},
    // CW2017 fuel gauge at I2C 0x63 on the SHARED touch/RTC bus SDA39/SCL38, 400 kHz, Wire.
    // BatteryMonitor uploads the 80-byte BATINFO battery profile (recovered from app1's
    // XTEink Cw2017PowerHal via Ghidra) if the gauge hasn't got one, then reads SoC from
    // reg 0x04. No charger IC on the gauge bus. {sda,scl,hz,gaugeAddr,chargerAddr,bus,type}
    {39, 38, 400000, 0x63, 0, 0, GaugeType::Cw2017},
    NO_MIC,
    // BM8563 RTC (PCF8563 register-compatible, class XTEink::BM8563Driver in the dump) at I2C
    // 0x51, sharing the GT911 touch bus SDA39/SCL38 at 400 kHz (recovered: driver init at IROM
    // 0x420a2834 adds device 0x51; the bus object is configured with {39,38,400000}). Bus 0
    // (Wire), matching the touch driver so both drive the same peripheral on the shared pins.
    {39, 38, 400000, 0x51, 0, 0, 0, RtcType::Pcf8563, ImuType::None},  // temp/hum + IMU: none
    1.2f,  // uiScale: 800x480 touch device — finger-sized chrome, like the other touch boards
    // Master peripheral-rail enable on GPIO1: the OEM board-init drives it HIGH first, before
    // any SPI/display/SD bring-up (recovered: standalone OUTPUT, level=1, acted on first in
    // board_begin at IROM 0x420a23dc). Carried as power.latch0 so holdPowerRails() asserts it
    // early — without it the panel rail and the SD slot both stay unpowered (the bring-up
    // symptom: EPD BUSY never asserts, SD returns 0xFF). GPIO2 is a second board-init output
    // driven LOW: the touch controller's active-LOW rail, modeled above as the TouchConfig
    // powerEnable=2 / powerEnableActiveHigh=false pair. NOTE: GPIO1/GPIO2 are therefore NOT the
    // ADC button ladder — that earlier assumption was wrong; the ladder pins remain unconfirmed.
    {1},
    0,  // displayControllerVariant: filled by the boot probe
    // Bezel overlap: the panel sits recessed, and 7px is the empirically-tuned
    // side inset that keeps an edge-hugging scroll indicator visible (was the
    // firmware's hardcoded X4 Pro scrollbar inset); top/bottom keep the X4
    // historical values pending measurement.
    {9, 7, 3, 7},
    true};  // batteryChargeStatusActiveHigh: GPIO21 STAT is driven HIGH while charging

// --- Xteink X4 Classic (X4C) — ESP32-S3, 800x480 EPD, NO touch, NO frontlight ---
// The X4C shares the X4 Pro's ESP32-S3 board, glass, and display stack (SSD1677 /
// UC8179 / UC8279, selected the same way at boot), but DROPS the GT911 touchscreen
// and the warm/cool frontlight. The GPIOs those freed up (touch-power GPIO2,
// SD-power GPIO5, frontlight GPIO8/GPIO9) are reused as four extra discrete front
// ("Bottom Key") buttons.
//
// Evidence: reverse-engineered from the stock flash dump (flashx4c.bin, app0 =
// xteink_app v7.0.11). Board tag `ESP32S3_X4_CLA` (rev `ESP32S3_X4R2_CLA`), default
// panel string `ESP32S3_X4_CLA_SSD1677`. The single board hardware-init function
// FUN_4214c798 constructs the SPI display bus (FUN_4214d260(bus,11,12,13,14) ->
// MOSI11/SCLK12/CS13/DC14), the BM8563 RTC and the Cw2017 gauge on I2C SDA39/SCL38
// @400kHz, and registers every GPIO. The GPIO config call's mode arg is decoded from
// unambiguous pins: SPI drive lines + the GPIO1 rail use mode 1 = OUTPUT, the STAT
// line uses mode 0 = plain INPUT, buttons use mode 2 = input+ISR. Confidence:
//   HIGH   : display MOSI11/SCLK12/CS13/DC14/RST10/BUSY18. FUN_4214d260 stores
//            GPIO14 as the derived bus's D/C pin. The boot path binds the remaining
//            display tuple as bus/GPIO10/GPIO18; FUN_42148418 pulses tuple[1]
//            HIGH->LOW->HIGH as RESET, while tuple[2] is the BUSY input. GPIO6 is
//            attached
//            to the storage object; FUN_4214d4a8 pulses it HIGH for 80 ms, LOW for
//            120 ms, then runs SDMMC with the active-low gate held LOW. Also confirmed:
//            GPIO1 power rail, the discrete button GPIOs (0/7/3 primary cluster +
//            2/5/8/9 front keys), charge-STAT=GPIO21, touch ABSENT, frontlight ABSENT,
//            and the SSD1677/UC8179/UC8279 controller set + hw_calib/screenType.
// Physical button layout is the X4 Pro's two SIDE keys (page turn) plus the C3
// X4's four BOTTOM keys, so the mapping mirrors both boards (see the input field).
// As a buttons-only device (DigitalButtons + NO_TOUCH) with all six nav actions
// mapped, the UI shows side-bezel button hints, like the X4/X3.
//   PENDING hardware: the role of GPIO4 (configured as an input but NOT
//            interrupt-attached, so not a button), plus confirmation of the
//            charge-STAT polarity and panel orientation. See
//            docs/xteink-x4c-support.md.
constexpr BoardProfile XTEINK_X4_CLASSIC = {
    Board::XteinkX4Classic,
    "xteink_x4_classic",
    InputStyle::DigitalButtons,
    DisplayController::SSD1677,  // boot default; NVS screenType selects UC8179/UC8279
    800,
    480,
    // Display SPI, recovered from the stock X4C image. No MISO; the controller comes
    // from NVS screenType. GPIO1 supplies the panel/peripheral rail.
    // {SCLK, MOSI, CS, DC, RST, BUSY, powerEnable}
    {12, 11, 13, 14, 10, 18, PIN_UNASSIGNED},
    XTEINK_DISPLAY_SPI_HZ,  // displaySpiHz: 10 MHz
    // SD SPI view retained only for consistency; the card mounts via the native SDMMC
    // block device (sdmmc field below). GPIO6 is its active-low enable; the stock mount
    // pulses HIGH->LOW and leaves it LOW while the card is in use.
    {41, 40, 42, 45, 6, true, 0, false},
    // Seven discrete active-low GPIO buttons (each an input+ISR in the board init;
    // NOT an ADC ladder): six navigation keys plus power. Physical layout = the two
    // side keys of the X4 Pro PLUS the
    // four bottom keys of the C3 X4, so the logical mapping mirrors both:
    //   * Two SIDE keys (page turn, like the X4 Pro): Left=GPIO0 -> up/prev,
    //     Right=GPIO7 -> down/next.
    //   * Four BOTTOM keys (like the normal X4's cluster): left/right/confirm/back on
    //     GPIO2/5/8/9 (stock "Bottom Key 1-4", array order 2,5,8,9). Because there is
    //     no touchscreen, these physical keys are how the reader gets back/confirm, and
    //     with all six nav actions mapped the UI renders side-bezel button hints (the
    //     device is InputStyle::DigitalButtons + NO_TOUCH, like the X4/X3). This order
    //     is confirmed by hardware testing: the old GPIO8/9 left/right assignment made
    //     the physical Confirm/Back keys act as Up/Down.
    //   * Power=GPIO3. (GPIO4 is a non-interrupt input, role PENDING — not a button.)
    // {back, confirm, left, right, up, down, power, powerActiveHigh}
    // back=GPIO9, confirm=GPIO8, left=GPIO5, right=GPIO2 (all confirmed on hardware).
    {9, 8, 5, 2, 0, 7, 3, false},
    PIN_UNASSIGNED,  // batteryAdc: uses the CW2017 gauge, not an ADC pin
    21,              // batteryChargeStatus: GPIO21 STAT (carried from X4 Pro), active-HIGH (tail)
    2.0f,
    PIN_UNASSIGNED,  // usbDetect: native S3 USB detects the cable
    NO_TOUCH,        // no touchscreen — stock instantiates NoTouchDriver
    NO_FRONTLIGHT,   // no frontlight — stock reports "Frontlight hardware is disabled on this board"
    NO_AUDIO,
    NO_LEDS,
    NO_FLIP,  // panel mount transform pending hardware; native SSD1677 scan is 800x480 landscape
    // Native SDMMC 1-bit: CLK=41 CMD=42 DAT0=40, slot 1. D1/D2/D3 are unused.
    // Its GPIO6 gate is carried by sd.powerEnable above.
    {41, 42, 40, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 1},
    // CW2017 fuel gauge at I2C 0x63 on the shared bus SDA39/SCL38 400 kHz (same as X4 Pro).
    {39, 38, 400000, 0x63, 0, 0, GaugeType::Cw2017},
    NO_MIC,
    // Shared I2C bus SDA39/SCL38 @400k: BM8563 RTC (PCF8563-compatible) @0x51, plus a
    // QMI8658 6-axis IMU @0x6B (RE-confirmed: WHO_AM_I reg0==0x05, CTRL1/2/3/7 init on
    // addr 0x6B, no INT pin). {sda,scl,hz,rtcAddr,tempHumAddr,imuAddr,bus,rtcType,imuType}
    {39, 38, 400000, 0x51, 0, 0x6B, 0, RtcType::Pcf8563, ImuType::Qmi8658},
    1.0f,  // uiScale: button-navigated device (no touch) — original pixel-era chrome sizes
    // GPIO1 is the board's master peripheral/panel rail. GPIO10 is display RESET,
    // not a power latch, and is initialized by EpdBus.
    {1, PIN_UNASSIGNED},
    0,  // displayControllerVariant: filled by the boot probe
    {9, 7, 3, 7},  // bezel insets: carried from X4 Pro (same glass), pending measurement
    true};  // batteryChargeStatusActiveHigh: GPIO21 STAT driven HIGH while charging

constexpr BoardProfile ONEPAGE = {
    Board::OnePage,
    "onepage",
    InputStyle::OnePageAdcLadder,
    DisplayController::SSD1677,
    800,
    480,
    // Display SPI: SCLK 22, MOSI 23, CS 25, DC 8, RST 27, BUSY 29, powerEnable PIN_UNASSIGNED
    {22, 23, 25, 8, 27, 29, PIN_UNASSIGNED},
    20000000,  // displaySpiHz: SSD1677 write limit (SD transactions remain at 20 MHz)
    // MicroSD (shared SPI bus): SCLK 22, MISO 24, MOSI 23, CS 26, powerEnable 27
    {22, 24, 23, 26, 27, false, 20000000, true},
    // Input: 4-key front ADC ladder on GPIO4 + 3 side GPIO keys (UP=6, DOWN=9, POWER=2)
    // {back, confirm, left, right, up, down, power, powerActiveHigh, adcLadderPin}
    {PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 6, 9, 2, false, 4},
    5,               // batteryAdc: GPIO5 (ADC1_CH3)
    11,              // batteryChargeStatus: GPIO11 (LM66200 ST open-drain, low=USB present)
    2.0f,            // batteryDividerMultiplier
    11,              // usbDetect: GPIO11 (LM66200 ST)
    NO_TOUCH,        // touch: no touch
    NO_FRONTLIGHT,   // frontlight: none
    NO_AUDIO,        // audio: none
    NO_LEDS,         // leds: none
    NO_FLIP,         // orientation
    NO_SDMMC,        // sdmmc: none (SPI)
    NO_GAUGE,        // batteryGauge: none (ADC)
    NO_MIC,          // mic
    NO_SENSORS,      // sensors
    1.0f,            // uiScale: 1.0
    // Power: latch0, latch1, chargeEnable (GPIO10, active-high)
    {PIN_UNASSIGNED, PIN_UNASSIGNED, 10, true},
    0,               // displayControllerVariant
    {0, 0, 0, 0},    // viewableInsets: full 800x480 panel frame
    false,           // batteryChargeStatusActiveHigh: low = USB present
    NO_I2C_FRONTLIGHT,
    {},      // haptic: none
    0,       // headerOffsetY
    0,       // cornerRadius
    0,       // tabBarOffsetY
    100,     // tabBarHeightPct
    100,     // tabBarWidthPct
    0,       // wifiMaxTxPower: radio default
    false};  // usbDetectActiveHigh: GPIO11 is low while a cable is attached

static_assert(ONEPAGE.displayWidth / 8 * ONEPAGE.displayHeight == 48000,
              "OnePage framebuffer must be 48,000 bytes (800/8 x 480)");

// --- Silkscreen — ESP32-S3-WROOM-1-N16R8, 4.26" 800x480, SSD1677 or UC8279D ----
// Open-hardware reader base board, successor of de-link. Pin map and electrical
// rules: silkscreen-pcb docs/HARDWARE.md §13 (GPIO map) and §13.1 (firmware
// contract). The panel is a Good Display GDEQ0426T82 (SSD1677) or the custom
// panel (UC8279D, same geometry and scan), told apart at every cold boot by the
// display-bus probe (displayProbe below). Panel VDDIO/VCI sit on the always-on
// 3V3 with no switch (§6.1), and the LDO enable is tied to VIN, so there is no
// power latch (§3.5). The eight keys are on two ADC ladders (IO1, IO4; §9.1).
// The front light (§7) is an optional TPS923610 block driven only when the build
// sets FREEINK_CAP_FRONTLIGHT; otherwise IO42 (ADIM) and IO40 (COLOR_SEL) stay
// parked LOW. Only a switch-on the user asks for (or Restore Light on Wake) runs
// the boost, and each one probes for a load, since a board may have no light.
// Touch (§8) is an optional tail on J4, probed at boot; the keys stay in use when
// it is fitted.
// The same board also takes the Xteink X3's 3.68" 792x528 panel on J2, with no touch
// (the "x3 build", a board cut at y 62.00): SILKSCREEN_PANEL_368 selects SILKSCREEN_368,
// derived from SILKSCREEN below the profile, which carries every other value.
//
// Software over-voltage trip on the front light's LED rail (LED_SW), in mV. 23 V
// clears the bonded ~15 V panel light on J3 and an external J6 string of up to
// 22 V Vf, and stays below the TPS923610's minimum OVP threshold (24.25 V,
// SNVSCN8 §6.5), so an open string, which the driver takes to its OVP, reads
// above it.
#ifndef SILKSCREEN_FRONTLIGHT_TRIP_MV
#define SILKSCREEN_FRONTLIGHT_TRIP_MV 23000
#endif
static_assert(SILKSCREEN_FRONTLIGHT_TRIP_MV < 24250,
              "Silkscreen front-light trip must stay below the TPS923610 minimum OVP (24.25 V)");
// Warm/cool blend (§7): COLOR_SEL time-multiplexed at this frequency, its duty the
// warm share, as the first port did. HARDWARE.md §7 leaves the blend frequency to
// the bench (C9 re-slews LED_SW by the strings' Vf difference at each edge); 0 goes
// back to the fixed warm/cool selection.
#ifndef SILKSCREEN_FRONTLIGHT_BLEND_HZ
#define SILKSCREEN_FRONTLIGHT_BLEND_HZ 10000
#endif
// Touch tail on J4's alternate jumpers (R43/R66 fitted, HARDWARE.md §8), for a GT911
// tail: -DSILKSCREEN_TOUCH_ALT_JUMPERS=1 adds the GT911 fallback, whose probe drives
// TP_INT (IO41) through its address-strap reset. Off by default: the standard tail
// is the FT6336U on the default jumpers, and a touchless board then never drives IO41.
#ifndef SILKSCREEN_TOUCH_ALT_JUMPERS
#define SILKSCREEN_TOUCH_ALT_JUMPERS 0
#endif
static_assert(SILKSCREEN_TOUCH_ALT_JUMPERS == 0 || SILKSCREEN_TOUCH_ALT_JUMPERS == 1,
              "SILKSCREEN_TOUCH_ALT_JUMPERS is 0 (default jumpers, FT6336U) or 1 (alternate jumpers, GT911 fallback)");
// Panel controller override for a unit whose probe misbehaves:
// -DSILKSCREEN_DISPLAY_CONTROLLER=ssd1677 or =uc8279 runs that controller and
// skips the probe. The separate 4.5-inch tests select their fixed driver below.
// The 3.68" variant (SILKSCREEN_PANEL_368) has no such choice: its controller is the
// X3's UC8279d, fixed in SILKSCREEN_368, and it never probes. =uc8279 is accepted
// there and changes nothing (an env that already sets it keeps building); =uc8253 and
// =ssd1677 are refused below, with the reason.
namespace silkscreen_display {
constexpr DisplayController ssd1677 = DisplayController::SSD1677;
constexpr DisplayController uc8253 = DisplayController::UC8253;  // declared so that asking for it is refused with a reason
constexpr DisplayController uc8279 = DisplayController::UC8279;
constexpr DisplayController SSD1677 = ssd1677;
constexpr DisplayController UC8253 = uc8253;
constexpr DisplayController UC8279 = uc8279;
#if FREEINK_SILKSCREEN_450 && defined(SILKSCREEN_DISPLAY_CONTROLLER)
#error "Silkscreen 4.5-inch tests fix the controller; remove SILKSCREEN_DISPLAY_CONTROLLER"
#endif
#if FREEINK_SILKSCREEN_450_UC8179
constexpr bool FORCED = true;
constexpr DisplayController CONTROLLER = DisplayController::UC8179;
#elif FREEINK_SILKSCREEN_450_SSD2677
constexpr bool FORCED = true;
constexpr DisplayController CONTROLLER = DisplayController::SSD2677;
#elif FREEINK_SILKSCREEN_450_UC8279
constexpr bool FORCED = true;
constexpr DisplayController CONTROLLER = DisplayController::UC8279;
#elif defined(SILKSCREEN_DISPLAY_CONTROLLER)
constexpr bool FORCED = true;
constexpr DisplayController CONTROLLER = SILKSCREEN_DISPLAY_CONTROLLER;
#else
constexpr bool FORCED = false;
constexpr DisplayController CONTROLLER = ssd1677;  // until the probe finds an UltraChip part
#endif
}  // namespace silkscreen_display
static_assert(silkscreen_display::CONTROLLER != silkscreen_display::uc8253,
              "SILKSCREEN_DISPLAY_CONTROLLER=uc8253 is refused: no Silkscreen build links the UC8253 driver. The 3.68\" "
              "variant is UC8279d only (the owner's SEO368NQW25 module answers the X3 VER read with 00 0F 00, a "
              "driven UltraChip answer the UC8253 recipe leaves blank, and runs on the UC8279d driver)");
static_assert(!SILKSCREEN_PANEL_368 || !silkscreen_display::FORCED ||
                  silkscreen_display::CONTROLLER != silkscreen_display::ssd1677,
              "SILKSCREEN_DISPLAY_CONTROLLER=ssd1677 is refused for the 3.68\" variant: its controller is the X3's "
              "UC8279d, fixed in SILKSCREEN_368 (=uc8279 is accepted and changes nothing), and the SSD1677 driver "
              "is not linked for it");
// Designated initializers (C++20; they must follow declaration order): upstream
// appends fields to BoardProfile and its sub-structs, which would shift a
// positional initializer. A member left out takes its default member
// initializer, or zero where it has none, so every pin is named explicitly.
constexpr BoardProfile SILKSCREEN = {
    .board = Board::Silkscreen,
    .name = "silkscreen",
    .inputStyle = InputStyle::AdcLadders,  // two key ladders (adcLadders below) + IO18 power button
    // SSD1677 (X4 GDEQ0426T82 config) until the probe finds a UC8279
    .displayController = silkscreen_display::CONTROLLER,
    .displayWidth = 800,
    .displayHeight = 480,
    // Display SPI (4-wire, BS=GND, no MISO): SCLK 13, MOSI 12, CS 14, DC 21, RST 47,
    // BUSY 48. No panel power switch (§6.1). BUSY has no external pull, so while
    // awake an SSD1677's active-high BUSY gets the internal pull-down and a UC8279's
    // active-low BUSY_N the pull-up: a missing panel reads not-busy either way. The
    // probe reads the controller back half-duplex on SDI (IO12, R29).
    .display = {.sclk = 13,
                .mosi = 12,
                .cs = 14,
                .dc = 21,
                .rst = 47,
                .busy = 48,
                .powerEnable = PIN_UNASSIGNED,
                .busyPullDown = true,
                .busyPullUp = true},
    .displaySpiHz =
        FREEINK_SILKSCREEN_450 ? 10000000 : 20000000,  // 4.5-inch tests use 10 MHz; normal builds keep 20 MHz
    // SD: SPI pins unused (4-bit SDMMC below). IO10 SD_ACTIVATE gates SD_VDD through
    // Q7 and is active-LOW: LOW = card powered (§5).
    .sd = {.sclk = PIN_UNASSIGNED,
           .miso = PIN_UNASSIGNED,
           .mosi = PIN_UNASSIGNED,
           .cs = PIN_UNASSIGNED,
           .powerEnable = 10,
           .separateSpi = false,
           .spiHz = 0,
           .powerActiveHigh = false},
    // PWR_BUTTON IO18: SW10 to 3V3 through R62, R76 100k pull-down, pressed ~3.0 V, so
    // no internal pulls (§9.2).
    .input = {.back = PIN_UNASSIGNED,
              .confirm = PIN_UNASSIGNED,
              .left = PIN_UNASSIGNED,
              .right = PIN_UNASSIGNED,
              .up = PIN_UNASSIGNED,
              .down = PIN_UNASSIGNED,
              .power = 18,
              .powerActiveHigh = true,
              .adcLadderPin = PIN_UNASSIGNED,
              .powerExternalPull = true},
    .batteryAdc = 8,                        // BAT_MONIT IO8 = P+/2 (ADC1_CH7, §3.6)
    .batteryChargeStatus = PIN_UNASSIGNED,  // USB_STAT IO9 is an analog ladder, not a digital /STAT (§3.7)
    .batteryDividerMultiplier = 2.0f,       // R12/R10 1M/1M
    .usbDetect = PIN_UNASSIGNED,            // no GPIO senses VBUS (§4)
    // Touch (§8): optional -T01C/-FT01C tail on J4, controller VDD on the unswitched 3V3
    // (R42). The GDEQ0426T82-FT01C drawing names an FT6336U at 0x38, driven through the
    // FT5x06 path (INT-gated polling, G_MODE set at begin). SDA 38 / SCL 39 are the shared
    // sensor bus, so the touch runs at the sensor-bus clock. INT IO41 has no board
    // pull-up, so the FT path uses INPUT_PULLUP while awake. RST IO11: >= 5 ms LOW, then
    // >= 300 ms before the first transaction. J6 exposes the bus, so 0x38 counts as touch
    // only with a FocalTech chip id (requireFocalTechId). A GT911 at 0x5D (0x14 via
    // i2cAddressAlt), reset through its INT strap sequence, is the fallback only on the
    // alternate jumpers (SILKSCREEN_TOUCH_ALT_JUMPERS). The orientation (swapXY, flipY,
    // raw 0-799 / 0-479 after the swap) is an UNVERIFIED guess carried over from the
    // first port; map the corners at bring-up. Asleep in deep sleep (hibernateInSleep),
    // and the eight keys stay the primary input when touch is fitted.
    .touch = {.controller = TouchController::Ft5x06,
              .sda = 38,
              .scl = 39,
              .irq = 41,
              .reset = 11,
              .i2cAddress = 0x38,
              .rawMinX = 0,
              .rawMaxX = 799,
              .rawMinY = 0,
              .rawMaxY = 479,
              .synthesizeConfirm = false,
              .i2cAddressAlt = 0x14,
              .irqActiveLow = true,
              .gt911CoordsAtByte0 = false,
              .powerEnable = PIN_UNASSIGNED,
              .swapXY = true,
              .flipX = false,
              .flipY = true,
              .hasHomeKey = false,
              .powerEnableActiveHigh = true,
              .optional = true,
              .resetPulseMs = 5,
              .resetSettleMs = 300,
              .fallbackController = SILKSCREEN_TOUCH_ALT_JUMPERS ? TouchController::Gt911 : TouchController::None,
              .fallbackAddr = static_cast<uint8_t>(SILKSCREEN_TOUCH_ALT_JUMPERS ? 0x5D : 0),
              .hibernateInSleep = true,
              .buttonsAlongsideTouch = true,
              .requireFocalTechId = true},
    // Front light (§7, §13.1): TPS923610 ADIM on IO42 is both enable and analog dimming.
    // 25 kHz carrier (TI: 10-200 kHz) at 10 bits: Arduino-ESP32 3.x clocks LEDC from the
    // 40 MHz XTAL, and 40 MHz / 25 kHz = 1600 >= 2^10 (11 bits would need 2048).
    // COLOR_SEL IO40 HIGH = warm (Q5), LOW = cool through the U12 inverter. Enable: dark
    // >= 3 ms, IO42 HIGH 150 us (>= 100 us), then the carrier. LED_MONIT IO2 = LED_SW x
    // 120k / 1.12M, so V_LED_SW = mV x 9.333.
    // Load probe, a reading every 20 ms for 500 ms after each enable: with no string on
    // the selected side, LED_SW reaches U10's OVP (24.25-25.5 V) within a few ms and
    // LED_MONIT follows it (10.7 ms RC). Through U10's retries LED_SW sags only slowly
    // (C9 x R39+R41, about 5.3 s), to about 23.25 V, 1 % above the 23 V trip, so any
    // one reading above the trip decides. After a trip, COLOR_SEL moves only once
    // LED_SW is at 15 V or less, the bonded string's forward voltage at 13 mA: C9 left
    // near the OVP level would otherwise discharge through the other string (§13.1).
    // Warmth between the ends blends: COLOR_SEL on a 10 kHz / 10-bit carrier (40 MHz /
    // 10 kHz = 4000), once both strings have lit through a probe since the last reset.
    // The second string is checked lit, over the same 500 ms window as the first:
    // B8 has not yet scoped how fast an open string drives LED_SW to the OVP from a
    // running boost at the lowest brightness. Shorten it once it has.
    .frontlight = {.gpio = 42,
                   .pwmFrequency = 25000,
                   .pwmResolutionBits = 10,
                   .activeHigh = true,
                   .gpioWarm = PIN_UNASSIGNED,
                   .viaPm1Pwm = false,
                   .colorSelectGpio = 40,
                   .colorSelectWarmHigh = true,
                   .enablePulseUs = 150,
                   .offDwellMs = 3,
                   .monitorAdc = 2,
                   .monitorScaleX1000 = 9333,
                   .monitorTripMv = SILKSCREEN_FRONTLIGHT_TRIP_MV,
                   .loadProbeWindowMs = 500,
                   .railSafeV = 15,
                   .loadProbePeriodMs = 20,
                   .colorBlendHz = SILKSCREEN_FRONTLIGHT_BLEND_HZ,
                   .blendConfirmWindowMs = 500,
                   .maximumLegacyPercent = 50,
                   .restoreHoldoffMs = 250,
                   .startupIdleMinMv = 1000,
                   .startupIdleMaxMv = 6000,
                   .startupRiseMinMv = 6000},
    .audio = NO_AUDIO,
    .leds = NO_LEDS,
    .orientation = NO_FLIP,
    // 4-bit SDMMC: CLK 7, CMD 15, D0 6, D1 5, D2 17, D3 16 (§5), 20 MHz. The 10k bus
    // pull-ups sit on the gated SD_VDD, so no internal pull-ups, and the bus is parked
    // LOW before the gate goes off: 50 ms off (>= 20 ms, SD_VDD < 0.5 V after ~7.4 ms),
    // 20 ms settle after power-on (§5, §13.1).
    .sdmmc = {.clk = 7,
              .cmd = 15,
              .d0 = 6,
              .d1 = 5,
              .d2 = 17,
              .d3 = 16,
              .busWidth = 4,
              .maxFreqKhz = 20000,
              .internalPullups = false,
              .parkLowWhenOff = true,
              .powerOffMs = 50,
              .powerOnSettleMs = 20},
    .batteryGauge = NO_GAUGE,
    .mic = NO_MIC,
    // DS3231MZ RTC (U13) at 0x68 on the shared I2C bus SDA 38 / SCL 39, 2.2k external
    // pull-ups (§10). 100 kHz until 400 kHz is measured on the board; the touch
    // controller runs at the same clock. EN32KHZ cleared; the alternate U14 RV-8263-C7
    // (PCF85063-compatible) is probed at 0x51. No backup cell, so time is fetched again
    // whenever the RTC reports it lost. The pull-ups are on the always-on 3V3 and J6
    // exposes the bus, so a stuck bus is freed at boot and the bus is released before
    // deep sleep (1.5 mA per line held LOW), and 0x68 is written only once its registers
    // show the DS3231 pattern (rtcIdentityCheck): a J6 device there is left alone.
    .sensors = {.i2cSda = 38,
                .i2cScl = 39,
                .i2cHz = 100000,
                .rtcAddr = 0x68,
                .tempHumidityAddr = 0,
                .imuAddr = 0,
                .i2cBus = 0,
                .rtcType = RtcType::Ds3231,
                .imuType = ImuType::None,
                .imuSwapXY = false,
                .imuFlipX = false,
                .imuFlipY = false,
                .rtcLowPower = true,
                .rtcFallbackType = RtcType::Pcf85063,
                .rtcFallbackAddr = 0x51,
                .rtcResyncWhenInvalid = true,
                .i2cBusRecovery = true,
                .rtcIdentityCheck = true},
    .uiScale = 1.0f,  // button-navigated
    // power: no latch, 3V3 is live whenever USB or a cell is present (§3.5), so "off" is
    // deep sleep and every awake minute comes out of the cell.
    // - Sleep at 3.4 V on P+, above the ~3.3 V "0%" point; the DW01A 2.4 V trip is a last
    //   resort. With the radio on, allow 100 mV: P+ sits 0.24-0.35 Ω behind the cell
    //   (§3.6), 25-105 mV at a 100-300 mA Wi-Fi average.
    // - A power button still held 5 s into sleep entry wakes on its release instead of
    //   spinning (R62/R76 draw 30 µA while held, §9.2).
    // - Sleep-or-boot is decided before SD, touch and the panel start. After 3 abnormal
    //   resets in a row, sleep at once.
    // - Firmware writes need 3.6 V on battery. 15 min without input or client traffic
    //   on battery ends any screen, and network screens drop the radio when done.
    // - On battery: a wake with no input sleeps after 3 min, the SD-error screen after
    //   60 s, and 60 min without input ends any screen, client traffic or not.
    // - A ladder may be built without its pull-up (R4/R28, no keys on it, §9.1): one
    //   that floats is switched off at boot. IO18 idles at ~1.76 V with R36 and R72 both
    //   fitted (§9.2), a wake storm or a dead button: that is found at boot and IO18 is
    //   then never armed.
    // - On USB, P+ below 2.5 V, or the charger's no-battery blink on USB_STAT, is no
    //   cell, or one too flat to charge (the charger is enabled only while the cell
    //   shows above about 1-1.8 V, §3.3): the UI says so instead of a charge state.
    .power = {.latch0 = PIN_UNASSIGNED,
              .latch1 = PIN_UNASSIGNED,
              .chargeEnable = PIN_UNASSIGNED,
              .chargeEnableActiveHigh = false,
              .lowBatteryCutoffMv = 3400,
              .releaseWaitMaxMs = 5000,
              .earlyWakeDecision = true,
              .abnormalResetLimit = 3,
              .cutoffRadioAllowanceMv = 100,
              .firmwareUpdateMinMv = 3600,
              .awakeCeilingMin = 15,
              .radioOffWhenIdle = true,
              .wakeNoInputTimeoutS = 180,
              .storageErrorSleepS = 60,
              .awakeInputCapMin = 60,
              .ladderPresenceProbe = true,
              .powerPinIdleCheck = true,
              .noChargeableCellNotice = true},
    .displayControllerVariant = 0,  // a UC8279's LUT_VER, filled by the boot probe
    // Every measured case window is the active area + 0.5-0.7 mm.
    .viewableInsets = {.top = 0, .right = 0, .bottom = 0, .left = 0},
    .batteryChargeStatusActiveHigh = false,  // unused (no digital STAT)
    .i2cFrontlight = NO_I2C_FRONTLIGHT,
    // parkedPins {pin, boot, sleep}. EPD CS has no pull-up: HIGH before any SCLK edge
    // and through sleep (§6.1). SCLK, MOSI and DC LOW until SPI takes them and through
    // sleep: the SSD1677 stays powered (§6.1), and an unheld RTC pad is undefined in deep
    // sleep. ADIM and COLOR_SEL LOW (§7, §13.1). Touch reset HIGH at boot and through
    // sleep: J4 VDD is unswitched (§8), and an FT6336U's ~3 kΩ RSTN pull-up would draw
    // ~1.1 mA from a LOW pin and reset the chip out of hibernate.
    .parkedPins = {{14, PinPark::High, PinPark::High},
                   {13, PinPark::Low, PinPark::Low},
                   {12, PinPark::Low, PinPark::Low},
                   {21, PinPark::Low, PinPark::Low},
                   {42, PinPark::Low, PinPark::Low},
                   {40, PinPark::Low, PinPark::Low},
                   {11, PinPark::High, PinPark::High}},
    // adcLadders: windows in calibrated mV (11 dB), centred in the chord gaps (§9.1).
    // LEFT starts at 1090 so LEFT+OK (<= ~1089 mV) stays rejected; LEFT+BACK aliases
    // to LEFT and UP(1)+UP(2) to UP. The UP(2)/released split is provisional until
    // measured (bring-up B5). The host test
    // libs/hardware/InputManager/test/host/test_adc_ladder_decode.cpp copies these
    // windows, the 3000 mV released floor and the 2-sample debounce: change both
    // together.
    .adcLadders = {.ladders = {{.pin = 1,
                                .count = 4,
                                .keys = {{0, 200, LadderButton::Right},
                                         {1090, 1290, LadderButton::Left},
                                         {2075, 2325, LadderButton::Confirm},
                                         {2680, 2935, LadderButton::Back}}},
                               {.pin = 4,
                                .count = 4,
                                .keys = {{0, 200, LadderButton::Down},
                                         {1690, 1920, LadderButton::Up},
                                         {2400, 2665, LadderButton::Down},
                                         {2745, 2995, LadderButton::Up}}}},
                   .releasedMinMv = 3000,
                   .oversample = 16,
                   .stableSamples = 2},
    // chargeLadder: USB_STAT IO9 (§3.7, §13.1): > 2.6 V charger idle, 1.8-2.6 V on
    // battery, 0.8-1.35 V charging, 0.35-0.7 V complete (only once stable for 8
    // samples; a swing of >= 70 mV there is the no-battery blink). 1 Hz, 0.5 s settle.
    // A reading stuck outside every window for 30 s (the on-battery level is not yet
    // measured, and could land in a gap) drops the last state, so the cutoff and the
    // awake ceiling fall back to the cell reading instead of trusting a stale
    // "external power". The host test
    // libs/hardware/BatteryMonitor/test/host/test_charge_ladder_decoder.cpp copies
    // the windows and the debounce, Complete, blink and unknown-hold counts: change
    // both together.
    .chargeLadder = {.pin = 9,
                     .count = 4,
                     .windows = {{2601, 0xFFFF, ChargeState::ExternalIdle},
                                 {1800, 2600, ChargeState::OnBattery},
                                 {800, 1350, ChargeState::Charging},
                                 {350, 700, ChargeState::Complete}},
                     .minIntervalMs = 1000,
                     .settleAfterBootMs = 500,
                     .debounceSamples = 2,
                     .completeStableSamples = 8,
                     .blinkDeltaMv = 70,
                     .oversample = 16,
                     .unknownHoldSamples = 30},
    // displayProbe: probe at every cold boot (~115 ms with an SSD1677; the verdict
    // is not stored in NVS, so a panel swapped with the power off is always found),
    // reuse it on a deep-sleep wake, and take any UltraChip answer (a stable driven
    // FLG included) as a UC8279 (the custom panel's UC8279D). Both panels are
    // X4-class glass.
    .displayProbe = {.forced = silkscreen_display::FORCED,
                     .ultraChipController = DisplayController::UC8279,
                     .cacheAcrossDeepSleep = true,
                     // Also true for the 3.68" variant, which inherits this field and ultraChipController (and
                     // sets forced and no cache itself, in derive()): its X3 glass is not the X4's, but the
                     // consumer's X4 panel policies (CrossPoint's xteinkClassPanel(), the reader overlay's
                     // refresh) are the ones it needs. Pinned below.
                     .x4ClassPanel = true}};

static_assert(SILKSCREEN.displayWidth / 8 * SILKSCREEN.displayHeight == 48000,
              "Silkscreen framebuffer must be 48,000 bytes (800/8 x 480)");
static_assert(40000000u / SILKSCREEN.frontlight.pwmFrequency >= (1u << SILKSCREEN.frontlight.pwmResolutionBits),
              "Silkscreen front-light LEDC resolution is not reachable from the 40 MHz XTAL at this frequency");
static_assert(SILKSCREEN.frontlight.maximumLegacyPercent > 0 && SILKSCREEN.frontlight.maximumLegacyPercent < 100,
              "Silkscreen frontlight needs a reduced legacy brightness range");
static_assert(SILKSCREEN.frontlight.startupIdleMinMv > 0 &&
                  SILKSCREEN.frontlight.startupIdleMinMv < SILKSCREEN.frontlight.startupIdleMaxMv &&
                  SILKSCREEN.frontlight.startupIdleMaxMv <= SILKSCREEN.frontlight.startupRiseMinMv &&
                  SILKSCREEN.frontlight.startupRiseMinMv < SILKSCREEN.frontlight.monitorTripMv,
              "Silkscreen frontlight startup bounds must precede its over-voltage trip");
static_assert(SILKSCREEN.frontlight.colorBlendHz == 0 ||
                  40000000u / SILKSCREEN.frontlight.colorBlendHz >= (1u << SILKSCREEN.frontlight.pwmResolutionBits),
              "Silkscreen colour-blend resolution is not reachable from the 40 MHz XTAL at this frequency");
// A switch-on may find no light fitted (§13.1), so a build with the light needs the probe.
static_assert(!FREEINK_DEVICE_SILKSCREEN || !FREEINK_CAP_FRONTLIGHT || FREEINK_CAP_FRONTLIGHT_PROBE,
              "Silkscreen with the front light needs FREEINK_CAP_FRONTLIGHT_PROBE: the boost may be enabled unloaded");
static_assert(SILKSCREEN.frontlight.railSafeV * 1000u < SILKSCREEN.frontlight.monitorTripMv,
              "Silkscreen front-light rail-safe level must sit below the trip level");
static_assert(SILKSCREEN.frontlight.loadProbePeriodMs != 0 &&
                  SILKSCREEN.frontlight.loadProbePeriodMs * 10u <= SILKSCREEN.frontlight.loadProbeWindowMs,
              "Silkscreen front-light probe needs a reading period and at least 10 readings in its window");
static_assert(SILKSCREEN.frontlight.blendConfirmWindowMs == 0 ||
                  SILKSCREEN.frontlight.loadProbePeriodMs * 5u <= SILKSCREEN.frontlight.blendConfirmWindowMs,
              "Silkscreen blend check needs at least 5 readings in its window");
static_assert(SILKSCREEN.input.power >= 0 && SILKSCREEN.input.power <= 21,
              "Silkscreen wakes only by ext1 on the power button, which must be an RTC GPIO (0-21, §13.1)");
// IO18 is biased by R62 and R76 (§9.2). PowerManager::armWakeOnPins() keeps upstream's RTC pull and its
// RTC_PERIPH override off a power pin only while the profile says the board biases it itself.
static_assert(SILKSCREEN.input.powerExternalPull,
              "Silkscreen's power pin is biased by R62 and R76: without powerExternalPull the SDK puts an RTC pull "
              "on it and keeps RTC_PERIPH powered (POWER.md ZD-01, PB-02)");
// J4 touch VDD is unswitched (§8): a fitted tail must get its sleep command, which
// needs the touch code. A board with no tail loses nothing, since the probe caches
// it as absent. The 3.68" variant has no J4 and no tail: its profile is NO_TOUCH
// (asserted below), so it builds without the touch code, and must.
static_assert(FREEINK_CAP_TOUCH || !FREEINK_SILKSCREEN_426_OR_450 || !SILKSCREEN.touch.hibernateInSleep,
              "Silkscreen needs FREEINK_CAP_TOUCH: a fitted touch tail must be hibernated before deep sleep");
// The eight keys exist only as ADC-ladder data.
static_assert(FREEINK_CAP_ADC_LADDERS || !FREEINK_DEVICE_SILKSCREEN,
              "Silkscreen needs FREEINK_CAP_ADC_LADDERS: its keys are two ADC ladders");
// J6 exposes the touch and RTC addresses (§11), and the ladder and power-pin checks
// are power-policy data.
static_assert(!FREEINK_DEVICE_SILKSCREEN || (FREEINK_CAP_PROBE_IDENTITY && FREEINK_CAP_POWER_POLICY),
              "Silkscreen needs FREEINK_CAP_PROBE_IDENTITY and FREEINK_CAP_POWER_POLICY: its boot checks use them");
// The controller rules hang on the probe policy: without it the 4.26" board's forced-controller override is
// ignored (the panel is probed anyway), BUSY gets no pull-up, the cached verdict is never checked against the
// panel, and the UltraChip driver-free sleep is not compiled.
static_assert(!FREEINK_DEVICE_SILKSCREEN || FREEINK_CAP_DISPLAY_PROBE_POLICY,
              "Silkscreen needs FREEINK_CAP_DISPLAY_PROBE_POLICY: its controller probe, override, cache and "
              "BUSY handling are behind it");

// --- Silkscreen with the Xteink X3's 3.68" panel (SILKSCREEN_PANEL_368) ------
// The board cut at y 62.00 with the X3's 792x528 panel on J2, 4-wire SPI + DC + RST + BUSY_N as
// the 4.26" panel, and no touch hardware at all: no J4 tail, no controller, no pin (the "x3
// build", docs/silkscreen/MODULARITY.md). The controller is the X3's newer-batch UC8279d and only
// that (owner decision, 2026-10-11): the owner's SEO368NQW25 module answers the X3 stock VER read
// with 00 0F 00, a driven UltraChip answer that is neither the 0x66 of the X3's own UC8279d module
// nor the 0xFF of a UC8253, the UC8253 recipe left it blank, and the UC8279d driver ran it. So the
// profile knows its controller and probes nothing: no VER read, no verdict cache. It is derived
// from SILKSCREEN and overrides only the display and touch data below, so the pins, the power
// policy, the key and charge ladders, the light, the card, the RTC and the parked pins cannot
// drift from the profile the board was validated with.
namespace silkscreen_368 {
constexpr BoardProfile derive(BoardProfile p) {
  p.name = "silkscreen_368";
  p.displayController = DisplayController::UC8279;  // fixed in data: SILKSCREEN_DISPLAY_CONTROLLER is not read here
  p.displayWidth = 792;
  p.displayHeight = 528;
  // BUSY_N idles HIGH on the UC8279d and has no external pull on this board: the UltraChip pull-up
  // while awake (EpdBus), none of the SSD1677's pull-down. Neither is held into sleep.
  p.display.busyPullDown = false;
  p.display.busyPullUp = true;
  p.displaySpiHz = XTEINK_DISPLAY_SPI_HZ;  // the X3's proven 10 MHz, not the SSD1677's 20
  p.touch = NO_TOUCH;
  // displayProbe is SILKSCREEN's, but the controller is known: forced (the build chose it: leave the bus
  // alone, a cold boot and a deep-sleep wake make no bus traffic for identification) and no verdict cache.
  // ultraChipController and x4ClassPanel stay SILKSCREEN's, and so does a field upstream appends to
  // DisplayProbeConfig and SILKSCREEN sets; the asserts below pin what the variant stands on.
  p.displayProbe.forced = true;
  p.displayProbe.cacheAcrossDeepSleep = false;
  return p;
}

// Field-wise pin comparisons for the asserts below (not memcmp: the structs have padding).
constexpr bool same(const DisplayPins& a, const DisplayPins& b) {
  return a.sclk == b.sclk && a.mosi == b.mosi && a.cs == b.cs && a.dc == b.dc && a.rst == b.rst &&
         a.busy == b.busy && a.powerEnable == b.powerEnable;
}
constexpr bool same(const SdPins& a, const SdPins& b) {
  return a.sclk == b.sclk && a.miso == b.miso && a.mosi == b.mosi && a.cs == b.cs &&
         a.powerEnable == b.powerEnable && a.separateSpi == b.separateSpi && a.spiHz == b.spiHz &&
         a.powerActiveHigh == b.powerActiveHigh && a.powerCycleOnMount == b.powerCycleOnMount;
}
constexpr bool same(const SdmmcPins& a, const SdmmcPins& b) {
  return a.clk == b.clk && a.cmd == b.cmd && a.d0 == b.d0 && a.d1 == b.d1 && a.d2 == b.d2 && a.d3 == b.d3 &&
         a.busWidth == b.busWidth && a.maxFreqKhz == b.maxFreqKhz && a.internalPullups == b.internalPullups &&
         a.parkLowWhenOff == b.parkLowWhenOff && a.powerOffMs == b.powerOffMs &&
         a.powerOnSettleMs == b.powerOnSettleMs;
}
constexpr bool same(const InputPins& a, const InputPins& b) {
  return a.back == b.back && a.confirm == b.confirm && a.left == b.left && a.right == b.right && a.up == b.up &&
         a.down == b.down && a.power == b.power && a.powerActiveHigh == b.powerActiveHigh &&
         a.adcLadderPin == b.adcLadderPin && a.toggleSwitch == b.toggleSwitch &&
         a.powerExternalPull == b.powerExternalPull;
}
// The probe policy fields the variant inherits: all but forced and cacheAcrossDeepSleep, which derive() sets.
constexpr bool sameInheritedProbePolicy(const DisplayProbeConfig& a, const DisplayProbeConfig& b) {
  return a.ultraChipController == b.ultraChipController && a.x4ClassPanel == b.x4ClassPanel;
}
constexpr bool sameParkedPins(const BoardProfile& a, const BoardProfile& b) {
  constexpr int count = sizeof(BoardProfile::parkedPins) / sizeof(ParkedPin);
  for (int i = 0; i < count; ++i) {
    if (a.parkedPins[i].pin != b.parkedPins[i].pin || a.parkedPins[i].boot != b.parkedPins[i].boot ||
        a.parkedPins[i].sleep != b.parkedPins[i].sleep) {
      return false;
    }
  }
  return true;
}
constexpr bool noTouch(const TouchConfig& t) {
  return t.controller == TouchController::None && t.sda < 0 && t.scl < 0 && t.irq < 0 && t.reset < 0 &&
         t.powerEnable < 0 && !t.optional && t.fallbackController == TouchController::None && !t.hibernateInSleep &&
         !t.buttonsAlongsideTouch && !t.requireFocalTechId;
}
// Profile names are string literals, compared character by character: the addresses of two literals are not
// something a constant expression can rely on.
constexpr bool sameName(const char* a, const char* b) {
  while (*a != '\0' && *a == *b) {
    ++a;
    ++b;
  }
  return *a == *b;
}
// The data that tells the 3.68" variant from the 4.26" board it derives from (and either from another device).
constexpr bool sameProfile(const BoardProfile& a, const BoardProfile& b) {
  return sameName(a.name, b.name) && a.displayWidth == b.displayWidth && a.displayHeight == b.displayHeight &&
         a.touch.controller == b.touch.controller && a.displayController == b.displayController;
}
}  // namespace silkscreen_368

constexpr BoardProfile SILKSCREEN_368 = silkscreen_368::derive(SILKSCREEN);

namespace silkscreen_front_keys {
constexpr BoardProfile derive(BoardProfile panel) {
  panel.input.power = PIN_UNASSIGNED;
  panel.input.up = PIN_UNASSIGNED;
  panel.input.down = PIN_UNASSIGNED;
  panel.adcLadders.ladders[1] = {};
  panel.power.powerPinIdleCheck = false;
  return panel;
}
}  // namespace silkscreen_front_keys

constexpr BoardProfile SILKSCREEN_750 = [] {
  auto panel = silkscreen_front_keys::derive(SILKSCREEN);
  panel.name = "silkscreen_750";
  panel.displayController = DisplayController::UC8179;
  panel.displaySpiHz = 10000000;
  panel.display.busyPullDown = false;
  panel.display.busyPullUp = true;
  panel.touch = NO_TOUCH;
  panel.displayProbe.forced = true;
  panel.displayProbe.cacheAcrossDeepSleep = false;
  panel.displayProbe.ultraChipController = DisplayController::UC8179;
  return panel;
}();
static_assert(SILKSCREEN_750.displayWidth == 800 && SILKSCREEN_750.displayHeight == 480,
              "Silkscreen 7.5-inch requires the 800x480 GDEY075T7");
static_assert(silkscreen_368::same(SILKSCREEN_750.display, SILKSCREEN.display) &&
                  silkscreen_368::same(SILKSCREEN_750.sdmmc, SILKSCREEN.sdmmc) &&
                  silkscreen_368::same(SILKSCREEN_750.input, silkscreen_front_keys::derive(SILKSCREEN).input) &&
                  silkscreen_368::sameParkedPins(SILKSCREEN_750, SILKSCREEN),
              "Silkscreen 7.5-inch retains the board wiring and parked pins");
static_assert(!FREEINK_SILKSCREEN_750 || (!FREEINK_CAP_TOUCH && !SILKSCREEN_TOUCH_ALT_JUMPERS),
              "SILKSCREEN_PANEL_750 has no touch hardware");
static_assert(!FREEINK_SILKSCREEN_750 || (!FREEINK_DRIVER_SSD1677 && !FREEINK_DRIVER_UC8279 &&
                                          !FREEINK_DRIVER_UC8253_X3 && !FREEINK_DRIVER_UC8179 &&
                                          !FREEINK_DRIVER_UC8279_X4),
              "SILKSCREEN_PANEL_750 links only the GDEY075T7 UC8179 driver");
static_assert(!FREEINK_SILKSCREEN_750 || !silkscreen_display::FORCED,
              "SILKSCREEN_PANEL_750 fixes UC8179; remove SILKSCREEN_DISPLAY_CONTROLLER");

constexpr BoardProfile SILKSCREEN_576 = [] {
  auto panel = silkscreen_front_keys::derive(SILKSCREEN);
  panel.name = "silkscreen_576";
  panel.displayWidth = 920;
  panel.displayHeight = 680;
  panel.displayController = DisplayController::SSD2677;
  panel.displaySpiHz = 10000000;
  panel.display.busyPullDown = false;
  panel.display.busyPullUp = true;
  panel.touch = NO_TOUCH;
  panel.displayProbe.forced = true;
  panel.displayProbe.cacheAcrossDeepSleep = false;
  return panel;
}();
static_assert(SILKSCREEN_750.input.power == PIN_UNASSIGNED && SILKSCREEN_576.input.power == PIN_UNASSIGNED &&
                  SILKSCREEN_750.adcLadders.ladders[1].pin == PIN_UNASSIGNED &&
                  SILKSCREEN_576.adcLadders.ladders[1].pin == PIN_UNASSIGNED &&
                  SILKSCREEN_750.adcLadders.ladders[0].pin == 1 &&
                  SILKSCREEN_576.adcLadders.ladders[0].keys[0].button == LadderButton::Right &&
                  SILKSCREEN_750.adcLadders.ladders[0].count == 4 && SILKSCREEN_576.adcLadders.ladders[0].count == 4,
              "Large Silkscreen panels use four front keys and IO1 Right wake, without side or power keys");
static_assert(SILKSCREEN_750.input.up < 0 && SILKSCREEN_750.input.down < 0 && SILKSCREEN_576.input.up < 0 &&
                  SILKSCREEN_576.input.down < 0 && SILKSCREEN_576.adcLadders.ladders[0].pin == 1 &&
                  SILKSCREEN_750.adcLadders.ladders[0].keys[0].button == LadderButton::Right &&
                  SILKSCREEN_750.adcLadders.ladders[0].keys[0].maxMv <= 200 &&
                  SILKSCREEN_576.adcLadders.ladders[0].keys[0].maxMv <= 200,
              "Front-key-only profiles must not restore side inputs or move the low-level wake key");
static_assert(!FREEINK_SILKSCREEN_576 || (!FREEINK_CAP_TOUCH && !SILKSCREEN_TOUCH_ALT_JUMPERS &&
                                          !FREEINK_CAP_FRONTLIGHT && !FREEINK_CAP_WARMLIGHT),
              "SILKSCREEN_PANEL_576 has no touch or frontlight hardware");
static_assert(!FREEINK_SILKSCREEN_576 || FREEINK_DEVICE_COUNT == 1,
              "SILKSCREEN_PANEL_576 requires a Silkscreen-only build");
static_assert(!FREEINK_SILKSCREEN_450 || FREEINK_DEVICE_COUNT == 1,
              "Silkscreen 4.5-inch tests require a Silkscreen-only build");
static_assert(!FREEINK_SILKSCREEN_450_UC8279 || (FREEINK_DRIVER_UC8279 && !FREEINK_DRIVER_UC8279_X4 &&
                                                 !FREEINK_DRIVER_UC8179 && !FREEINK_DRIVER_SSD1677),
              "Silkscreen external-waveform UC8279 test links only the UC8279d driver");
static_assert(!FREEINK_SILKSCREEN_576 || !silkscreen_display::FORCED,
              "SILKSCREEN_PANEL_576 fixes SSD2677; remove SILKSCREEN_DISPLAY_CONTROLLER");

constexpr BoardProfile SILKSCREEN_COMPILED = [] {
  if constexpr (FREEINK_SILKSCREEN_368) return SILKSCREEN_368;
  if constexpr (FREEINK_SILKSCREEN_750) return SILKSCREEN_750;
  if constexpr (FREEINK_SILKSCREEN_576) return SILKSCREEN_576;
  return SILKSCREEN;
}();

// The 3.68" framebuffer is 99 bytes a row, 52,272 bytes in all (the X3's X3_BUFFER_SIZE).
static_assert(SILKSCREEN_368.displayWidth / 8 == 99 &&
                  SILKSCREEN_368.displayWidth / 8 * SILKSCREEN_368.displayHeight == 52272,
              "Silkscreen 3.68\" framebuffer must be 52,272 bytes (792/8 x 528)");
// The profile cannot drift from the validated board: every pin the panel does not change is SILKSCREEN's.
static_assert(silkscreen_368::same(SILKSCREEN_368.display, SILKSCREEN.display),
              "Silkscreen 3.68\" display pins must be the 4.26\" board's: only the BUSY pulls differ");
static_assert(silkscreen_368::same(SILKSCREEN_368.sd, SILKSCREEN.sd) &&
                  silkscreen_368::same(SILKSCREEN_368.sdmmc, SILKSCREEN.sdmmc),
              "Silkscreen 3.68\" card pins must be the 4.26\" board's");
static_assert(silkscreen_368::same(SILKSCREEN_368.input, SILKSCREEN.input) &&
                  SILKSCREEN_368.batteryAdc == SILKSCREEN.batteryAdc &&
                  SILKSCREEN_368.batteryChargeStatus == SILKSCREEN.batteryChargeStatus &&
                  SILKSCREEN_368.usbDetect == SILKSCREEN.usbDetect,
              "Silkscreen 3.68\" input and battery pins must be the 4.26\" board's");
static_assert(silkscreen_368::sameParkedPins(SILKSCREEN_368, SILKSCREEN),
              "Silkscreen 3.68\" parkedPins must equal SILKSCREEN's, entry by entry (pin, boot level, sleep level); "
              "the host test checks that IO11 is parked HIGH");
// The controller is fixed in data and nothing is probed: the UC8279d, a forced policy (the build chose it, so a
// cold boot and a deep-sleep wake make no bus traffic for identification) and no verdict cache. The 4.26" board's
// SILKSCREEN_DISPLAY_CONTROLLER is not what sets any of it (it is refused above unless it is =uc8279).
static_assert(SILKSCREEN_368.displayController == DisplayController::UC8279,
              "Silkscreen 3.68\" is a UC8279d panel and only that: its profile's controller is fixed, not probed");
static_assert(SILKSCREEN_368.displayProbe.forced && !SILKSCREEN_368.displayProbe.cacheAcrossDeepSleep,
              "Silkscreen 3.68\" probes nothing: its probe policy is forced, and it keeps no verdict across deep sleep");
// The rest of the policy is SILKSCREEN's (derive() inherits it): a difference is a decision, taken in derive()
// and in this assert.
static_assert(silkscreen_368::sameInheritedProbePolicy(SILKSCREEN_368.displayProbe, SILKSCREEN.displayProbe),
              "Silkscreen 3.68\" probe policy must be the 4.26\" board's but for forced and cacheAcrossDeepSleep: "
              "ultraChipController and x4ClassPanel");
// CrossPoint's xteinkClassPanel() reads x4ClassPanel to give the reader's overlays the X4 panel's refresh policy,
// and isXteinkDevice() is false on this board, so the variant's X3 glass relies on the value staying true.
static_assert(SILKSCREEN_368.displayProbe.x4ClassPanel,
              "Silkscreen 3.68\" must keep displayProbe.x4ClassPanel true: the consumer's X4 panel policies are what "
              "the X3's glass needs here");
// No touch hardware, by data: no controller, no pin, no sleep command, no key remap.
static_assert(silkscreen_368::noTouch(SILKSCREEN_368.touch),
              "Silkscreen 3.68\" has no touch: NO_TOUCH, with no pin, fallback, hibernate or buttonsAlongsideTouch");
// ... and by build: the touch code is compiled out, and a variant env cannot forget it.
static_assert(!SILKSCREEN_PANEL_368 || !FREEINK_CAP_TOUCH,
              "SILKSCREEN_PANEL_368 has no touch hardware: build with FREEINK_CAP_TOUCH=0 (the default for it)");
static_assert(!SILKSCREEN_PANEL_368 || !SILKSCREEN_TOUCH_ALT_JUMPERS,
              "SILKSCREEN_TOUCH_ALT_JUMPERS is for a J4 touch tail, which the 3.68\" variant does not have");
// What the variant keeps behind the probe policy: the BUSY_N pull-up (EpdBus), the UltraChip driver-free sleep
// (PowerManager) and the x4ClassPanel the app reads through displayProbePolicy().
static_assert(!SILKSCREEN_PANEL_368 || FREEINK_CAP_DISPLAY_PROBE_POLICY,
              "SILKSCREEN_PANEL_368 needs FREEINK_CAP_DISPLAY_PROBE_POLICY: its BUSY_N pull-up, its UltraChip "
              "driver-free sleep and x4ClassPanel are behind it");
// Its one panel driver is the X3's UC8279d. The UC8253, SSD1677 and UC8279 X4 drivers are not linked, and a
// build that links another device's is not this variant's.
static_assert(!FREEINK_SILKSCREEN_368 || (FREEINK_DRIVER_UC8279 && !FREEINK_DRIVER_UC8253_X3 &&
                                          !FREEINK_DRIVER_SSD1677 && !FREEINK_DRIVER_UC8279_X4),
              "SILKSCREEN_PANEL_368 links the X3's UC8279d driver and no other panel driver (not the UC8253, the "
              "SSD1677 or the UC8279 X4 driver): do not combine it with a device that needs them");

// Largest framebuffer (bytes) over the devices compiled into this build, derived
// from the profiles above. The display facade allocates for the active panel.
constexpr uint32_t cmax(uint32_t a, uint32_t b) { return a > b ? a : b; }
constexpr uint32_t panelBytes(const BoardProfile& p) {
  return static_cast<uint32_t>(p.displayWidth / 8) * p.displayHeight;
}
constexpr uint32_t MAX_FRAMEBUFFER_BYTES =
    cmax(cmax(cmax(FREEINK_DEVICE_X4 ? panelBytes(XTEINK_X4) : 0u, FREEINK_DEVICE_X3 ? panelBytes(XTEINK_X3) : 0u),
              cmax(FREEINK_DEVICE_M5 ? panelBytes(M5STACK_PAPER_COLOR) : 0u,
                   FREEINK_DEVICE_MURPHY ? panelBytes(MURPHY_M3) : 0u)),
         cmax(cmax(cmax(FREEINK_DEVICE_DELINK ? panelBytes(DE_LINK) : 0u,
                        FREEINK_DEVICE_LILYGO ? panelBytes(LILYGO_T5S3) : 0u),
                   cmax(FREEINK_DEVICE_M5PAPER ? panelBytes(M5PAPER_V11) : 0u,
                        cmax(FREEINK_DEVICE_X4PRO ? panelBytes(XTEINK_X4_PRO) : 0u,
                             FREEINK_DEVICE_X4CLASSIC ? panelBytes(XTEINK_X4_CLASSIC) : 0u))),
              cmax(cmax(FREEINK_DEVICE_STICKY ? panelBytes(STICKY) : 0u,
                        FREEINK_DEVICE_PAPERMONO ? panelBytes(PAPER_MONO) : 0u),
                   cmax(cmax(FREEINK_DEVICE_PAPERS3 ? panelBytes(M5PAPER_S3) : 0u,
                             FREEINK_DEVICE_MURPHY_M4 ? panelBytes(MURPHY_M4) : 0u),
                        cmax(cmax(FREEINK_DEVICE_EEGO_A4 ? panelBytes(EEGO_A4) : 0u,
                                  FREEINK_DEVICE_ONEPAGE ? panelBytes(ONEPAGE) : 0u),
                             cmax(FREEINK_DEVICE_WS397 ? panelBytes(WS_EPAPER_397) : 0u,
                                  cmax(FREEINK_DEVICE_METALIO_EINK4 ? panelBytes(METALIO_EINK4) : 0u,
                                       cmax(FREEINK_DEVICE_PICCO ? panelBytes(PICCO) : 0u,
                                            FREEINK_DEVICE_SILKSCREEN
                                                ? panelBytes(SILKSCREEN_COMPILED)
                                                : (FREEINK_DEVICE_E1001 ? panelBytes(SEEED_E1001) : 0u)))))))));
// A 3.68" build sizes its framebuffer from SILKSCREEN_368, not the 4.26" profile it derives from.
static_assert(!FREEINK_SILKSCREEN_368 || MAX_FRAMEBUFFER_BYTES >= 52272u,
              "the Silkscreen 3.68\" build's framebuffer must hold 52,272 bytes");
static_assert(!FREEINK_SILKSCREEN_576 || MAX_FRAMEBUFFER_BYTES >= 78200u,
              "the Silkscreen 5.76-inch build's framebuffer must hold 78,200 bytes");

// Compile-time default device — the profile ACTIVE starts as. With a single
// device in the build this is the only device; with several same-MCU devices it
// is the boot default until the consumer calls selectDevice().
#if FREEINK_DEVICE_SILKSCREEN
constexpr BoardProfile DEFAULT_DEVICE = SILKSCREEN_COMPILED;
#elif FREEINK_DEVICE_METALIO_EINK4
constexpr BoardProfile DEFAULT_DEVICE = METALIO_EINK4;
#elif FREEINK_DEVICE_E1001
constexpr BoardProfile DEFAULT_DEVICE = SEEED_E1001;
#elif FREEINK_DEVICE_WS397
constexpr BoardProfile DEFAULT_DEVICE = WS_EPAPER_397;
#elif FREEINK_DEVICE_PICCO
constexpr BoardProfile DEFAULT_DEVICE = PICCO;
#elif FREEINK_DEVICE_ONEPAGE
constexpr BoardProfile DEFAULT_DEVICE = ONEPAGE;
#elif FREEINK_DEVICE_PAPERMONO
constexpr BoardProfile DEFAULT_DEVICE = PAPER_MONO;
#elif FREEINK_DEVICE_EEGO_A4
constexpr BoardProfile DEFAULT_DEVICE = EEGO_A4;
#elif FREEINK_DEVICE_M5
constexpr BoardProfile DEFAULT_DEVICE = M5STACK_PAPER_COLOR;
#elif FREEINK_DEVICE_MURPHY_M4
constexpr BoardProfile DEFAULT_DEVICE = MURPHY_M4;
#elif FREEINK_DEVICE_MURPHY
constexpr BoardProfile DEFAULT_DEVICE = MURPHY_M3;
#elif FREEINK_DEVICE_DELINK
constexpr BoardProfile DEFAULT_DEVICE = DE_LINK;
#elif FREEINK_DEVICE_LILYGO
constexpr BoardProfile DEFAULT_DEVICE = LILYGO_T5S3;
#elif FREEINK_DEVICE_M5PAPER
constexpr BoardProfile DEFAULT_DEVICE = M5PAPER_V11;
#elif FREEINK_DEVICE_PAPERS3
constexpr BoardProfile DEFAULT_DEVICE = M5PAPER_S3;
#elif FREEINK_DEVICE_STICKY
constexpr BoardProfile DEFAULT_DEVICE = STICKY;
#elif FREEINK_DEVICE_X4PRO
constexpr BoardProfile DEFAULT_DEVICE = XTEINK_X4_PRO;
#elif FREEINK_DEVICE_X4CLASSIC
constexpr BoardProfile DEFAULT_DEVICE = XTEINK_X4_CLASSIC;
#elif FREEINK_DEVICE_X3 && !FREEINK_DEVICE_X4
constexpr BoardProfile DEFAULT_DEVICE = XTEINK_X3;  // X3-only binary
#else
// X4-only or the dual X3+X4 C3 binary: boot as X4, runtime-swap to X3 on detect.
constexpr BoardProfile DEFAULT_DEVICE = XTEINK_X4;
#endif

// An S3 build boots with this profile: no consumer calls selectDevice() before it first reads ACTIVE, so
// DEFAULT_DEVICE is the line the 3.68" variant stands on. Every other assert is about SILKSCREEN_368 or the
// macro, so a chain that picked the 4.26" profile would pass them all and boot it onto the X3 drivers: pin
// it by its data.
#if FREEINK_DEVICE_SILKSCREEN
static_assert(!FREEINK_SILKSCREEN_368 ||
                  (DEFAULT_DEVICE.displayWidth == 792 && DEFAULT_DEVICE.displayHeight == 528 &&
                   DEFAULT_DEVICE.touch.controller == TouchController::None &&
                   silkscreen_368::sameName(DEFAULT_DEVICE.name, "silkscreen_368") &&
                   silkscreen_368::sameProfile(DEFAULT_DEVICE, SILKSCREEN_368)),
              "the Silkscreen 3.68\" build must boot as SILKSCREEN_368 (792x528, no touch, \"silkscreen_368\"): "
              "DEFAULT_DEVICE is the profile ACTIVE starts as");
static_assert(!FREEINK_SILKSCREEN_426_OR_450 || silkscreen_368::sameProfile(DEFAULT_DEVICE, SILKSCREEN),
              "the Silkscreen 4.26\" build must boot as SILKSCREEN: DEFAULT_DEVICE is the profile ACTIVE starts as");
static_assert(!FREEINK_SILKSCREEN_750 || silkscreen_368::sameProfile(DEFAULT_DEVICE, SILKSCREEN_750),
              "the Silkscreen 7.5-inch build must boot as SILKSCREEN_750");
static_assert(!FREEINK_SILKSCREEN_576 || silkscreen_368::sameProfile(DEFAULT_DEVICE, SILKSCREEN_576),
              "the Silkscreen 5.76-inch build must boot as SILKSCREEN_576");
#endif

// True when this build compiles InputManager's driver for `c` (FREEINK_TOUCH_*).
constexpr bool touchDriverCompiled(TouchController c) {
  switch (c) {
    case TouchController::None:
      return true;
    case TouchController::Chsc6x:
      return FREEINK_TOUCH_CHSC6X;
    case TouchController::Gt911:
      return FREEINK_TOUCH_GT911;
    case TouchController::Ft5x06:
      return FREEINK_TOUCH_FT5X06;
    case TouchController::Ft6336u:
      return FREEINK_TOUCH_FT6336U;
    case TouchController::Gslx680:
      return FREEINK_TOUCH_GSLX680;
    case TouchController::Cst816s:
      return FREEINK_TOUCH_CST816S;
    case TouchController::Tma525c:
      return FREEINK_TOUCH_TMA525C;
  }
  return false;
}

// Every profile selectDevice() can make ACTIVE in this build must find its touch
// driver compiled in. A device listed here with a touchless profile still gets
// its line, so a profile that later gains a controller is checked too. Builds
// with FREEINK_CAP_TOUCH=0 drop touch outright (InputManager::hasTouch() is false).
#if FREEINK_CAP_TOUCH
#define FREEINK_CHECK_TOUCH_DRIVER(device, profile)                         \
  static_assert(!(device) || touchDriverCompiled(profile.touch.controller), \
                #profile ".touch.controller has no InputManager driver in this build (see FREEINK_TOUCH_*)")
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_X4, XTEINK_X4);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_X3, XTEINK_X3);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_X3, XTEINK_X3_UC8279);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_M5, M5STACK_PAPER_COLOR);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_MURPHY, MURPHY_M3);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_MURPHY_M4, MURPHY_M4);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_DELINK, DE_LINK);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_LILYGO, LILYGO_T5S3);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_M5PAPER, M5PAPER_V11);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_STICKY, STICKY);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_X4PRO, XTEINK_X4_PRO);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_X4CLASSIC, XTEINK_X4_CLASSIC);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_PAPERMONO, PAPER_MONO);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_PAPERS3, M5PAPER_S3);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_EEGO_A4, EEGO_A4);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_ONEPAGE, ONEPAGE);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_METALIO_EINK4, METALIO_EINK4);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_WS397, WS_EPAPER_397);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_PICCO, PICCO);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_SILKSCREEN_426_OR_450, SILKSCREEN);
FREEINK_CHECK_TOUCH_DRIVER(FREEINK_DEVICE_SILKSCREEN&& SILKSCREEN_PANEL_368, SILKSCREEN_368);
#if FREEINK_SILKSCREEN_426_OR_450
static_assert(touchDriverCompiled(SILKSCREEN.touch.fallbackController),
              "Silkscreen touch fallback has no InputManager driver in this build (see FREEINK_TOUCH_*)");
#endif
FREEINK_CHECK_TOUCH_DRIVER(1, DEFAULT_DEVICE);  // a device missing above still boots as this
#undef FREEINK_CHECK_TOUCH_DRIVER
#endif

// Runtime-active profile. Defaults to DEFAULT_DEVICE — identical to the old
// compile-time behavior when only one device is in the build. A consumer that
// ships multiple same-MCU devices in one binary calls selectDevice() after its
// own hardware detection, before any pin is used.
inline BoardProfile ACTIVE = DEFAULT_DEVICE;

inline void holdPowerRails();  // defined below; used by selectDevice()
inline void releaseSdRail();   // defined below; used by holdPowerRails()

// Set ACTIVE to one of the devices compiled into this build. Returns false (and
// leaves ACTIVE unchanged) if `which` was not included via -DFREEINK_DEVICE_*.
inline bool selectDevice(Board which) {
  switch (which) {
#if FREEINK_DEVICE_X4
    case Board::XteinkX4:
      ACTIVE = XTEINK_X4;
      break;
#endif
#if FREEINK_DEVICE_X3
    case Board::XteinkX3:
      ACTIVE = XTEINK_X3;
      break;
    case Board::XteinkX3Uc8279:
      ACTIVE = XTEINK_X3_UC8279;
      break;
#endif
#if FREEINK_DEVICE_M5
    case Board::M5StackPaperColor:
      ACTIVE = M5STACK_PAPER_COLOR;
      break;
#endif
#if FREEINK_DEVICE_MURPHY
    case Board::MurphyM3:
      ACTIVE = MURPHY_M3;
      break;
#endif
#if FREEINK_DEVICE_MURPHY_M4
    case Board::MurphyM4:
      ACTIVE = MURPHY_M4;
      break;
#endif
#if FREEINK_DEVICE_DELINK
    case Board::DeLink:
      ACTIVE = DE_LINK;
      break;
#endif
#if FREEINK_DEVICE_LILYGO
    case Board::LilyGoT5S3:
      ACTIVE = LILYGO_T5S3;
      break;
#endif
#if FREEINK_DEVICE_M5PAPER
    case Board::M5PaperV11:
      ACTIVE = M5PAPER_V11;
      break;
#endif
#if FREEINK_DEVICE_STICKY
    case Board::Sticky:
      ACTIVE = STICKY;
      break;
#endif
#if FREEINK_DEVICE_X4PRO
    case Board::XteinkX4Pro:
      ACTIVE = XTEINK_X4_PRO;
      break;
#endif
#if FREEINK_DEVICE_X4CLASSIC
    case Board::XteinkX4Classic:
      ACTIVE = XTEINK_X4_CLASSIC;
      break;
#endif
#if FREEINK_DEVICE_PAPERMONO
    case Board::PaperMono:
      ACTIVE = PAPER_MONO;
      return true;
#endif
#if FREEINK_DEVICE_PAPERS3
    case Board::M5PaperS3:
      ACTIVE = M5PAPER_S3;
      break;
#endif
#if FREEINK_DEVICE_EEGO_A4
    case Board::EegoA4:
      ACTIVE = EEGO_A4;
      break;
#endif
#if FREEINK_DEVICE_ONEPAGE
    case Board::OnePage:
      ACTIVE = ONEPAGE;
      break;
#endif
#if FREEINK_DEVICE_METALIO_EINK4
    case Board::MetalioEInk4:
      ACTIVE = METALIO_EINK4;
      break;
#endif
#if FREEINK_DEVICE_WS397
    case Board::WsEpaper397:
      ACTIVE = WS_EPAPER_397;
      break;
#endif
#if FREEINK_DEVICE_PICCO
    case Board::Picco:
      ACTIVE = PICCO;
      break;
#endif
#if FREEINK_DEVICE_SILKSCREEN
    case Board::Silkscreen:
      ACTIVE = SILKSCREEN_COMPILED;
      break;
#endif
#if FREEINK_DEVICE_E1001
    case Board::SeeedE1001:
      ACTIVE = SEEED_E1001;
      break;
#endif
    default:
      return false;
  }
  // Runtime-selected boards resolve after the consumer's first-thing-in-setup()
  // holdPowerRails() call (the dual X3+X4 binary boots with the X4 profile and
  // detects the real board here), so re-assert the selected board's latch pins
  // now that they are known.
  holdPowerRails();
  return true;
}

inline bool isM5StackPaperColor() { return ACTIVE.board == Board::M5StackPaperColor; }
inline bool isMurphyM3() { return ACTIVE.board == Board::MurphyM3; }
inline bool isDeLink() { return ACTIVE.board == Board::DeLink; }
inline bool isM5PaperV11() { return ACTIVE.board == Board::M5PaperV11; }
inline bool isM5PaperS3() { return ACTIVE.board == Board::M5PaperS3; }
inline bool isSticky() { return ACTIVE.board == Board::Sticky; }
inline bool isX4Pro() { return ACTIVE.board == Board::XteinkX4Pro; }
inline bool isX4Classic() { return ACTIVE.board == Board::XteinkX4Classic; }
inline bool isPaperMono() { return ACTIVE.board == Board::PaperMono; }
inline bool isEegoA4() { return ACTIVE.board == Board::EegoA4; }
inline bool isMetalioEInk4() { return ACTIVE.board == Board::MetalioEInk4; }
inline bool isOnePage() { return ACTIVE.board == Board::OnePage; }
inline bool isWsEpaper397() { return ACTIVE.board == Board::WsEpaper397; }
inline bool isPicco() { return ACTIVE.board == Board::Picco; }
inline bool isSilkscreen() { return ACTIVE.board == Board::Silkscreen; }
inline bool isSeeedE1001() { return ACTIVE.board == Board::SeeedE1001; }
inline bool hasTouch() { return ACTIVE.touch.controller != TouchController::None; }
// Physical navigation keys: every board without touch, and touch boards that keep
// their keys (TouchConfig::buttonsAlongsideTouch).
inline bool hasFrontButtons() { return !hasTouch() || ACTIVE.touch.buttonsAlongsideTouch; }
inline bool hasHomeKey() { return ACTIVE.touch.hasHomeKey; }
inline bool hasPwmFrontlight() { return ACTIVE.frontlight.gpio != PIN_UNASSIGNED || ACTIVE.frontlight.viaPm1Pwm; }
inline bool hasI2cFrontlight() { return ACTIVE.i2cFrontlight.controller != I2cFrontlightController::None; }
inline bool hasColorTemperatureFrontlight() {
  return (ACTIVE.frontlight.gpio != PIN_UNASSIGNED &&
          (ACTIVE.frontlight.gpioWarm != PIN_UNASSIGNED || ACTIVE.frontlight.colorSelectGpio != PIN_UNASSIGNED)) ||
         ACTIVE.i2cFrontlight.controller == I2cFrontlightController::Lm3630a ||
         ACTIVE.i2cFrontlight.controller == I2cFrontlightController::PiccoDualLed;
}
inline bool hasAudio() { return ACTIVE.audio.output != AudioOutput::None; }

// Safety guard: a power-latch pin must never coincide with a display or SDMMC
// bus pin. A latch is driven hard HIGH (asserted) or LOW (power-off) and held
// across sleep — if that pin is really, say, the display CS (GPIO13 on the X4
// Pro) or an SDMMC line, asserting the "latch" would clobber the bus. This
// catches a mis-set profile or an X4-vs-X4Pro config mixup before it drives the
// wrong pin. (The GPIO13 battery latch is correct on the C3 X4, where 13 is not
// a bus pin; on the X4 Pro 13 is the display CS, so a latch there is rejected.)
inline bool latchConflictsWithBus(int8_t pin) {
  if (pin < 0) return false;
  const DisplayPins& d = ACTIVE.display;
  if (pin == d.sclk || pin == d.mosi || pin == d.cs || pin == d.dc || pin == d.rst || pin == d.busy) return true;
  const SdmmcPins& s = ACTIVE.sdmmc;
  if (s.busWidth != 0 && (pin == s.clk || pin == s.cmd || pin == s.d0 || pin == s.d1 || pin == s.d2 || pin == s.d3)) {
    return true;
  }
  return false;
}

// Drive `pin` as a push-pull output at `level` with both pulls off, without a
// glitch: GPIO_OUT is preset before the driver is enabled, and pinMode keeps it
// (and registers the pin, so later digitalWrite() calls are honoured). A pad
// hold from a previous sleep is released last, so a held level hands over to
// the driven one with no floating gap.
inline void driveParkedLevel(int8_t pin, uint8_t level) {
  const auto g = static_cast<gpio_num_t>(pin);
  gpio_set_level(g, level);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
  gpio_hold_dis(g);
}

// SDMMC park state (SdmmcPins::parkLowWhenOff), shared by the boot park,
// SdmmcBlockDevice and SDCardManager.
inline bool sdmmcParked = false;
inline uint32_t sdmmcParkedAtMs = 0;

// Gate the card off the way SdmmcPins::parkLowWhenOff requires: CLK/CMD/D0-D3
// driven LOW as outputs with both pulls off, then sd.powerEnable to its OFF
// level. With the bus pull-ups on the gated card rail, any HIGH bus line would
// back-feed the card. Records when the card went off; calling it again while
// parked re-drives the levels and keeps that time. The caller keeps the bus LOW
// for at least 20 ms before relying on the card being reset. Releases the bus
// holds that PowerManager::powerDownRailsForSleep() set for deep sleep.
inline void parkSdmmcBus() {
  const SdmmcPins& s = ACTIVE.sdmmc;
  for (const int8_t pin : {s.clk, s.cmd, s.d0, s.d1, s.d2, s.d3}) {
    if (pin < 0) continue;
    const auto g = static_cast<gpio_num_t>(pin);
    gpio_hold_dis(g);
    gpio_set_level(g, 0);
    gpio_set_direction(g, GPIO_MODE_OUTPUT);
    gpio_pullup_dis(g);
    gpio_pulldown_dis(g);
  }
  if (const int8_t en = ACTIVE.sd.powerEnable; en >= 0) {
    driveParkedLevel(en, ACTIVE.sd.powerActiveHigh ? LOW : HIGH);
  }
  if (!sdmmcParked) {
    sdmmcParked = true;
    sdmmcParkedAtMs = millis();
  }
}

// Leave the park for a mount: wait until the card has been off for at least
// offMs, release the bus to Hi-Z with no pulls, then drive sd.powerEnable ON.
inline void unparkSdmmcBus(uint16_t offMs) {
  if (sdmmcParked) {
    const uint32_t offFor = millis() - sdmmcParkedAtMs;
    if (offFor < offMs) delay(offMs - offFor);
  }
  const SdmmcPins& s = ACTIVE.sdmmc;
  for (const int8_t pin : {s.clk, s.cmd, s.d0, s.d1, s.d2, s.d3}) {
    if (pin < 0) continue;
    const auto g = static_cast<gpio_num_t>(pin);
    gpio_set_direction(g, GPIO_MODE_INPUT);
    gpio_pullup_dis(g);
    gpio_pulldown_dis(g);
  }
  if (const int8_t en = ACTIVE.sd.powerEnable; en >= 0) {
    driveParkedLevel(en, ACTIVE.sd.powerActiveHigh ? HIGH : LOW);
  }
  sdmmcParked = false;
}

// Release any pad hold left by deep sleep and drive `pin` to `level` as an output.
// Picco: the level and mode are set while the hold still freezes the pad, so a
// held pin goes straight to `level`. Releasing first lets it float and dip LOW
// before reaching `level`, which drops the keep-alive latch and cuts power on wake.
inline void driveReleasingHold(int8_t pin, uint8_t level) {
  if (pin < 0) return;
  const auto g = static_cast<gpio_num_t>(pin);
#if FREEINK_DEVICE_PICCO
  gpio_set_level(g, level);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
  gpio_hold_dis(g);
#else
  gpio_hold_dis(g);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
#endif
}

// Assert the board's power-rail latch pins. Battery-latched boards (e.g. the
// Sticky) must call this first thing in setup() or the board powers off when
// the user releases the power button. Releasing the pins (driving them LOW)
// is a software power-off. No-op on boards without a latch.
//
// It also applies the profile's parkedPins boot levels (first, so e.g. an EPD
// CS with no pull-up is HIGH before anything clocks the bus) and releases the
// holds the sleep levels left, and on parkLowWhenOff SDMMC boards it starts the
// boot with the card gated off and the bus parked (the mount then completes the
// power cycle). Both are no-ops on boards that do not set them.
inline void holdPowerRails() {
#if FREEINK_DEVICE_METALIO_EINK4
  if (isMetalioEInk4()) freeink::metalio::ensureBooted();
#endif
  for (const ParkedPin& p : ACTIVE.parkedPins) {
    if (p.pin < 0) continue;
    switch (p.boot) {
      case PinPark::Low:
        driveParkedLevel(p.pin, LOW);
        break;
      case PinPark::High:
        driveParkedLevel(p.pin, HIGH);
        break;
      case PinPark::InputNoPull:
        pinMode(p.pin, INPUT);
        break;
      case PinPark::None:
        break;
    }
    gpio_hold_dis(static_cast<gpio_num_t>(p.pin));  // the previous sleep's hold, after the boot level is set
  }
  if (FREEINK_SD_SDMMC && ACTIVE.sdmmc.parkLowWhenOff && ACTIVE.sdmmc.busWidth != 0) {
    parkSdmmcBus();
  }
  for (const int8_t pin : {ACTIVE.power.latch0, ACTIVE.power.latch1}) {
    if (pin < 0) continue;
    if (latchConflictsWithBus(pin)) {
      // Refuse to drive a bus pin as a latch — see latchConflictsWithBus().
#if defined(ENABLE_SERIAL_LOG)
      // esp_rom_printf, not Serial: this runs first thing in setup(), before
      // USB CDC enumerates, and consumers deprecate Serial.printf in headers.
      esp_rom_printf("[BOARD] power latch pin %d collides with a display/SD bus pin; skipping\n", pin);
#endif
      continue;
    }
    // A sleep or power-off hold survives a reset and a USB-powered deep-sleep
    // wake; a latch held HIGH must not dip while that hold is released.
    driveReleasingHold(pin, HIGH);
  }
  // Charger enable (see PowerConfig::chargeEnable). Held with gpio_hold_en so the
  // level survives esp_sleep_config_gpio_isolate() and deep sleep (PowerManager
  // calls gpio_deep_sleep_hold_en() before sleeping) — the charger must stay
  // enabled whether the firmware is awake or asleep.
  if (const int8_t ce = ACTIVE.power.chargeEnable; ce >= 0 && !latchConflictsWithBus(ce)) {
    driveReleasingHold(ce, ACTIVE.power.chargeEnableActiveHigh ? HIGH : LOW);
    gpio_hold_en(static_cast<gpio_num_t>(ce));
  }
#if FREEINK_DEVICE_PICCO
  // Picco: the GPIO0 enable carried as sd.powerEnable also feeds peripherals the
  // sensor bus needs. Stock turns it on in its power-manager begin, before the
  // RTC/IMU init (FUN_42011a00 -> FUN_420094f4); waiting for the SD mount left
  // the RTC unpowered (NACK) at probe time.
  if (isPicco()) releaseSdRail();
#endif
}

// Rescue the SD power rail before first display use. A previous firmware's
// sleep path may have latched the rail off with gpio_hold_en — a state that
// survives reset and reflashing — and on boards where SD shares the display's
// SPI bus an unpowered card clamps SCLK/MOSI so the panel never hears a
// command. Releases the hold, powers the card, and deselects its CS.
// SDCardManager::begin() does this itself; apps that skip SD should call this
// once before display.begin(). No-op on boards without a switched SD rail.
inline void releaseSdRail() {
  // ON level: HIGH for active-high rails, LOW for the active-low ones (X4 Pro's
  // GPIO5 powers the card while held LOW).
  driveReleasingHold(ACTIVE.sd.powerEnable, ACTIVE.sd.powerActiveHigh ? HIGH : LOW);
  if (ACTIVE.sd.cs >= 0) {
    pinMode(ACTIVE.sd.cs, OUTPUT);
    digitalWrite(ACTIVE.sd.cs, HIGH);
  }
}
inline bool hasMic() { return ACTIVE.mic.input != MicInput::None; }
inline bool hasHaptics() { return ACTIVE.haptic.gpio != PIN_UNASSIGNED; }
inline bool hasBuzzer() { return ACTIVE.audio.buzzer != PIN_UNASSIGNED; }
inline bool hasRtc() { return ACTIVE.sensors.rtcAddr != 0; }
inline bool hasTempHumidity() { return ACTIVE.sensors.tempHumidityAddr != 0; }
inline bool hasImu() { return ACTIVE.sensors.imuAddr != 0; }
inline bool hasLeds() { return ACTIVE.leds.data != PIN_UNASSIGNED && ACTIVE.leds.count > 0; }
inline bool hasChargeStatusLadder() {
#if FREEINK_CAP_CHARGE_LADDER
  return ACTIVE.chargeLadder.pin != PIN_UNASSIGNED && ACTIVE.chargeLadder.count > 0;
#else
  return false;
#endif
}
// The keys are InputStyle::AdcLadders data (false without FREEINK_CAP_ADC_LADDERS).
inline bool hasAdcLadders() {
#if FREEINK_CAP_ADC_LADDERS
  return ACTIVE.inputStyle == InputStyle::AdcLadders;
#else
  return false;
#endif
}
// Read the PowerConfig policy fields (every field after chargeEnableActiveHigh)
// through this: without FREEINK_CAP_POWER_POLICY it is an all-default constant,
// so each policy folds to off at compile time. The latches and the charge enable
// stay on ACTIVE.power.
#if FREEINK_CAP_POWER_POLICY
inline const PowerConfig& powerPolicy() { return ACTIVE.power; }
#else
constexpr PowerConfig powerPolicy() { return PowerConfig{}; }
#endif
// Read BoardProfile::displayProbe and DisplayPins::busyPullUp through these:
// without FREEINK_CAP_DISPLAY_PROBE_POLICY they are the defaults, so the policy
// folds away at compile time.
#if FREEINK_CAP_DISPLAY_PROBE_POLICY
inline const DisplayProbeConfig& displayProbePolicy() { return ACTIVE.displayProbe; }
inline bool displayBusyPullUp() { return ACTIVE.display.busyPullUp; }
#else
constexpr DisplayProbeConfig displayProbePolicy() { return DisplayProbeConfig{}; }
constexpr bool displayBusyPullUp() { return false; }
#endif
// Read TouchConfig::requireFocalTechId and SensorsConfig::rtcIdentityCheck
// through these: false without FREEINK_CAP_PROBE_IDENTITY, so the checks fold away.
#if FREEINK_CAP_PROBE_IDENTITY
inline bool touchIdentityCheck() { return ACTIVE.touch.requireFocalTechId; }
inline bool rtcIdentityCheck() { return ACTIVE.sensors.rtcIdentityCheck; }
#else
constexpr bool touchIdentityCheck() { return false; }
constexpr bool rtcIdentityCheck() { return false; }
#endif
// The 4.26" board's probe maps every UltraChip answer to the UC8279 X4 driver. The 3.68" variant's
// UltraChip answer is the X3's UC8279d, whose driver (Uc8279Driver) is asserted linked with the profile.
static_assert(!FREEINK_SILKSCREEN_426 ||
                  (FREEINK_DRIVER_UC8279 && FREEINK_SILKSCREEN_UC8279_AA && !FREEINK_DRIVER_UC8279_X4),
              "Silkscreen's UC8279 probe result must use its external-waveform driver with AA");

// Part names, for logs and diagnostics screens.
inline const char* controllerPartName(const DisplayController controller) {
  switch (controller) {
    case DisplayController::SSD1677:
      return "SSD1677";
    case DisplayController::SSD2677:
      return "SSD2677";
    case DisplayController::UC8253:
      return "UC8253";
    case DisplayController::ED2208:
      return "ED2208";
    case DisplayController::LgfxEpd:
      return "LovyanGFX EPD";
    case DisplayController::IT8951:
      return "IT8951";
    case DisplayController::UC8279:
      return "UC8279";
    case DisplayController::UC8179:
      return "UC8179";
    case DisplayController::UC8279C:
      return "UC8279C";
  }
  return "?";
}

}  // namespace BoardConfig
