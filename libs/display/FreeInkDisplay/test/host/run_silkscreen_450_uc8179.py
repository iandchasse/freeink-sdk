#!/usr/bin/env python3
"""Check forced X4 UC8179 routing with the actual Silkscreen profile."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
DISPLAY = HERE.parents[1]
HARDWARE = DISPLAY.parents[1] / "hardware"
STUBS = HARDWARE / "XteinkDetect/test/host/stubs"

with tempfile.TemporaryDirectory(prefix="freeink-450-uc8179-") as directory:
    root = Path(directory)
    shutil.copytree(DISPLAY / "src", root / "src")
    shutil.copytree(DISPLAY / "include", root / "include")
    shutil.copy2(HERE / "pro_stubs/EpdBus.h", root / "src/bus/EpdBus.h")
    for name in ("SPI.h", "esp_heap_caps.h", "sdkconfig.h"):
        shutil.copy2(HERE / "pro_stubs" / name, root / name)
    (root / "Arduino.h").write_text((STUBS / "Arduino.h").read_text() +
                                    "\n#define PROGMEM\n#define pgm_read_byte(p) (*(p))\n")
    binary = root / ("panel.exe" if os.name == "nt" else "panel")
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", "-Wno-unused-function", "-Wno-unused-variable",
                    "-DARDUINO=1", "-DBOARD_HAS_PSRAM=1", "-DEINK_DISPLAY_SINGLE_BUFFER_MODE=1",
                    "-DFREEINK_DEVICE_SILKSCREEN=1", "-DSILKSCREEN_PANEL_450_UC8179=1",
                    "-I" + str(root), "-I" + str(root / "include"), "-I" + str(STUBS),
                    "-I" + str(HARDWARE / "BoardConfig/include"), str(HERE / "test_silkscreen_450_uc8179.cpp"),
                    str(root / "src/FreeInkDisplay.cpp"), str(root / "src/driver/Uc8179Driver.cpp"),
                    "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True, timeout=15)
