#!/bin/sh
# Builds gesture, raw button and ADC ladder tests.
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/freeink-input-tests"
mkdir -p "$BUILD_DIR"
c++ -std=c++17 -Wall -Wextra -Werror test_multitouch_gesture_math.cpp -o "$BUILD_DIR/test_multitouch_gesture_math"
"$BUILD_DIR/test_multitouch_gesture_math"
c++ -std=c++17 -Wall -Wextra -Werror test_adc_ladder_decode.cpp -o "$BUILD_DIR/test_adc_ladder_decode"
"$BUILD_DIR/test_adc_ladder_decode"
c++ -std=c++17 -Wall -Wextra -Werror -Wno-unused-parameter \
  -DFREEINK_DEVICE_ONEPAGE=1 -DFREEINK_CAP_TOUCH=0 \
  -Imetalio_stubs -I../../include -I../../../BoardConfig/include \
  test_onepage_buttons.cpp ../../src/InputManager.cpp -o "$BUILD_DIR/test_onepage_buttons"
"$BUILD_DIR/test_onepage_buttons"
c++ -std=c++17 -Wall -Wextra -Werror test_front_back_confirm_chord.cpp -o "$BUILD_DIR/test_front_back_confirm_chord"
"$BUILD_DIR/test_front_back_confirm_chord"
