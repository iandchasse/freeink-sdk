#!/bin/sh
# Builds and runs the BQ27220 Design Capacity load against a model gauge, the
# SGM41562 charger decode (Picco) against a model charger, the AW32001 that
# some Picco units carry instead, the CW2015 gauge
# (EEGO A4) setup/read and ADC fallback against a model gauge, and the usbDetect
# external-power path (PaperS3: no charger IC and no gauge, so the profile's
# detect pin is the only source for "is a cable attached"; X3 must not read SDA).
# Silkscreen's charge-status ladder decoder runs first.
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/freeink-battery-tests"
mkdir -p "$BUILD_DIR"
"${PYTHON:-python3}" -I -B -X utf8 run_display_filter.py
c++ -std=c++17 -Wall -Wextra -Werror test_bq21040.cpp -o "$BUILD_DIR/test_bq21040"
"$BUILD_DIR/test_bq21040"
c++ -std=c++17 -Wall -Wextra -Werror -DFREEINK_DEVICE_SILKSCREEN=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_bq21040_power.cpp ../../src/BatteryMonitor.cpp -o "$BUILD_DIR/test_bq21040_power"
"$BUILD_DIR/test_bq21040_power"
c++ -std=c++17 -Wall -Wextra -Werror test_charge_ladder_decoder.cpp -o "$BUILD_DIR/test_charge_ladder_decoder"
"$BUILD_DIR/test_charge_ladder_decoder"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DFREEINK_DEVICE_X3=1 -DFREEINK_DEVICE_X4=1 -DFREEINK_BATTERY_I2C_GAUGE=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_bq27220_capacity.cpp -o "$BUILD_DIR/test_bq27220_capacity"
"$BUILD_DIR/test_bq27220_capacity"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DFREEINK_DEVICE_PICCO=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_sgm41562.cpp -o "$BUILD_DIR/test_sgm41562"
"$BUILD_DIR/test_sgm41562"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DFREEINK_DEVICE_PICCO=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_aw32001.cpp -o "$BUILD_DIR/test_aw32001"
"$BUILD_DIR/test_aw32001"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DFREEINK_DEVICE_EEGO_A4=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_cw2015.cpp -o "$BUILD_DIR/test_cw2015"
"$BUILD_DIR/test_cw2015"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DFREEINK_DEVICE_PAPERS3=1 -DFREEINK_BATTERY_I2C_GAUGE=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_adc_usb_detect.cpp ../../src/BatteryMonitor.cpp -o "$BUILD_DIR/test_adc_usb_detect"
"$BUILD_DIR/test_adc_usb_detect"

c++ -std=c++17 -Wall -Wextra -Werror -DFREEINK_DEVICE_PICCO=1 \
  -Istubs -I../../include -I../../../BoardConfig/include -I../../../XteinkDetect/test/host/stubs \
  test_estimate.cpp -o "$BUILD_DIR/test_estimate"
"$BUILD_DIR/test_estimate"
