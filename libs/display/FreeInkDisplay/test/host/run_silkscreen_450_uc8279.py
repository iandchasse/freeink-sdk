#!/usr/bin/env python3
"""Run forced and auto-selected external UC8279 with the real profile and facade."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
DISPLAY = HERE.parents[1]
HARDWARE = DISPLAY.parents[1] / "hardware"
STUBS = HARDWARE / "XteinkDetect/test/host/stubs"

with tempfile.TemporaryDirectory(prefix="freeink-450-uc8279-") as directory:
    root = Path(directory)
    shutil.copytree(DISPLAY / "src", root / "src")
    shutil.copytree(DISPLAY / "include", root / "include")
    shutil.copy2(HERE / "pro_stubs/EpdBus.h", root / "src/bus/EpdBus.h")
    for name in ("SPI.h", "esp_heap_caps.h", "sdkconfig.h"):
        shutil.copy2(HERE / "pro_stubs" / name, root / name)
    (root / "Arduino.h").write_text((STUBS / "Arduino.h").read_text() +
                                    "\n#define PROGMEM\n#define pgm_read_byte(p) (*(p))\n")
    binary = root / ("panel.exe" if os.name == "nt" else "panel")
    command = [os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", "-Wno-unused-function", "-Wno-unused-variable",
                    "-DARDUINO=1", "-DBOARD_HAS_PSRAM=1", "-DEINK_DISPLAY_SINGLE_BUFFER_MODE=1",
                    "-DFREEINK_DEVICE_SILKSCREEN=1",
                    "-I" + str(root), "-I" + str(root / "include"), "-I" + str(STUBS),
                    "-I" + str(HARDWARE / "BoardConfig/include"), str(HERE / "test_silkscreen_450_uc8279.cpp"),
                    str(root / "src/FreeInkDisplay.cpp"), str(root / "src/driver/Uc8279Driver.cpp"),
                    "-o", str(binary)]
    for aa in (0, 1):
        subprocess.run(command + ["-DSILKSCREEN_PANEL_450_UC8279=1",
                                  f"-DSILKSCREEN_PANEL_450_UC8279_AA={aa}"], check=True)
        subprocess.run([str(binary)], check=True, timeout=15)
    subprocess.run(command + [str(root / "src/driver/Ssd1677Driver.cpp")], check=True)
    subprocess.run([str(binary)], check=True, timeout=15)
