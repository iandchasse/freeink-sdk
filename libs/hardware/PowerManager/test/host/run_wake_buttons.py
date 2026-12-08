#!/usr/bin/env python3
"""Exercise production button-wake and ADC handoff code over recording GPIOs."""
from pathlib import Path
import os
import subprocess
import tempfile

from run_sleep_panel import ARDUINO_H, GPIO_H, matching_brace

HERE = Path(__file__).resolve().parent
LIBS = HERE.parents[3]


def function(text, signature):
    if text.count(signature) != 1:
        raise SystemExit(f"Expected one production function: {signature}")
    start = text.index(signature)
    brace = text.index("{", start)
    return text[start:matching_brace(text, brace) + 1] + "\n"


def main():
    power = (HERE.parents[1] / "src/PowerManager.cpp").read_text()
    inputs = (LIBS / "hardware/InputManager/src/InputManager.cpp").read_text()
    helpers = "".join(function(power, signature) for signature in (
        "int8_t wakePin()", "bool wakeActiveHigh()", "uint8_t wakePinMode()",
        "void prepareWakePinForSleep(", "bool powerPinUndefined()",
    ))
    methods = "".join(function(power, signature) for signature in (
        "void PowerManager::armWakeOnPins(", "bool PowerManager::armPowerButtonWakeup()",
        "bool PowerManager::waitForPowerButtonRelease()", "void PowerManager::deepSleepUntilPowerButton()",
    ))
    input_methods = "".join(function(inputs, signature) for signature in (
        "void InputManager::begin(", "bool InputManager::isPowerButtonPhysicallyPressed() const",
        "uint8_t InputManager::getAdcLadderState()",
        "void InputManager::applyStateChange(", "void InputManager::update()",
    ))
    input_header = (LIBS / "hardware/InputManager/include/InputManager.h").read_text()
    fields_start = input_header.index("#if FREEINK_CAP_ADC_LADDERS\n  // InputStyle::AdcLadders debounce")
    fields_end = input_header.index("  static constexpr int NUM_BUTTONS_1", fields_start)
    with tempfile.TemporaryDirectory(prefix="freeink-wake-buttons-") as tmp:
        scratch = Path(tmp)
        (scratch / "driver").mkdir()
        (scratch / "Arduino.h").write_text(ARDUINO_H)
        (scratch / "driver/gpio.h").write_text(GPIO_H)
        (scratch / "esp_rom_sys.h").write_text("#pragma once\ninline void esp_rom_printf(const char*, ...) {}\n")
        (scratch / "wake_helpers.inc").write_text(helpers)
        (scratch / "wake_methods.inc").write_text(methods)
        (scratch / "input_methods.inc").write_text(input_methods)
        (scratch / "input_ladder_fields.inc").write_text(input_header[fields_start:fields_end])
        (scratch / "input_chord_queries.inc").write_text(
            "#if FREEINK_SILKSCREEN_FRONT_KEYS_ONLY\n" +
            function(input_header, "bool wasBackConfirmChord() const") +
            function(input_header, "bool isFrontChordActive() const") + "#endif\n")
        for label, flags in (
            ("4.26-inch", []), ("3.68-inch", ["-DSILKSCREEN_PANEL_368=1"]),
            ("7.5-inch", ["-DSILKSCREEN_PANEL_750=1"]),
            ("5.76-inch", ["-DSILKSCREEN_PANEL_576=1"]),
        ):
            executable = scratch / label
            subprocess.run([
                os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra", "-Werror", "-Os",
                "-DFREEINK_DEVICE_SILKSCREEN=1", *flags,
                "-DSOC_PM_SUPPORT_EXT1_WAKEUP=1", "-DSOC_RTCIO_INPUT_OUTPUT_SUPPORTED=1",
                "-DSOC_PM_SUPPORT_RTC_PERIPH_PD=1", "-I", str(scratch),
                "-I", str(LIBS / "hardware/BoardConfig/include"),
                "-I", str(LIBS / "hardware/InputManager/include"),
                "-I", str(HERE.parents[1] / "include"), str(HERE / "test_wake_buttons.cpp"),
                "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)
            print(f"{label}: wake, release timeout and ADC ownership passed", flush=True)


if __name__ == "__main__":
    main()
