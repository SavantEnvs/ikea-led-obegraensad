#!/usr/bin/env bash
#
# mayhem/build.sh — host build of the ikea-led-obegraensad firmware's network handlers.
#
# Upstream only builds with PlatformIO for ESP32/ESP8266. Here the real firmware sources
# (src/*.cpp, the Draw/Animation/ArtNet plugins, lib/ArtnetWifi) are compiled UNMODIFIED for
# Linux against thin Arduino/ESPAsyncWebServer/Preferences/PubSubClient/WiFiUDP stand-ins in
# mayhem/shim, plus the real ArduinoJson (cached in the image under /opt/toolchains/deps).
# main.cpp, OTA, the web GUI blob and the display-only plugins are not built.
#
# Outputs: /mayhem/fuzz_<target> (libFuzzer), /mayhem/fuzz_<target>-standalone (run-once
# reproducer) and mayhem/build/selftest (normal flags; run by mayhem/test.sh).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${ARDUINOJSON_DIR:=/opt/toolchains/deps/ArduinoJson-7.4.3}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS

cd "$SRC"

TARGETS="websocket http_message mqtt http_json artnet"
FIRMWARE_SRCS="src/brightness_schedule.cpp src/config.cpp src/messages.cpp src/mqtt.cpp
  src/PluginManager.cpp src/scheduler.cpp src/screen.cpp src/signs.cpp src/storage.cpp
  src/webhandler.cpp src/websocket.cpp src/plugins/AnimationPlugin.cpp
  src/plugins/DrawPlugin.cpp src/plugins/ArtNet.cpp src/plugins/WeatherPlugin.cpp
  lib/ArtnetWifi/src/ArtnetWifi.cpp
  mayhem/harness/host_env.cpp"

# Neither ESP32 nor ESP8266 is defined: the firmware's portable (non-RTOS) paths are used.
# ARDUINO_ARCH_ESP8266 only selects ArtnetWifi's WiFi header (its #error otherwise).
COMMON_FLAGS="-std=gnu++17 -fexceptions -DARDUINO=10800 -DARDUINO_ARCH_ESP8266
  -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0
  -include host_prelude.h -I$SRC/mayhem/shim -I$ARDUINOJSON_DIR/include -I$SRC/include
  -I$SRC/lib/ArtnetWifi/src -I$SRC/mayhem/harness"

# compile_all <objdir> <flags...>: every firmware TU into <objdir>, in parallel
compile_all() {
  local objdir="$1"; shift
  mkdir -p "$objdir"
  printf '%s\n' $FIRMWARE_SRCS | xargs -P "$MAYHEM_JOBS" -I{} sh -c \
    'f="$1"; shift; o="$0/$(echo "$f" | tr / _).o"; exec '"$CXX"' "$@" -c "$f" -o "$o"' \
    "$objdir" {} $COMMON_FLAGS "$@"
}

# 1) Sanitized firmware objects (ASan+UBSan, DWARF 3) for the fuzzers.
FUZZ_OBJ="$SRC/mayhem/build/fuzz"
rm -rf "$FUZZ_OBJ"
# -fsanitize=fuzzer-no-link: SanitizerCoverage on the firmware itself, so libFuzzer and
# Mayhem get edge feedback from the code under test, not only from the harness.
FUZZ_CFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
compile_all "$FUZZ_OBJ" $FUZZ_CFLAGS
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$FUZZ_OBJ/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$FUZZ_OBJ/standalone_main.o"

# 2) One libFuzzer binary + one standalone reproducer per harness.
for t in $TARGETS; do
  $CXX $COMMON_FLAGS $FUZZ_CFLAGS -c "mayhem/harness/fuzz_$t.cpp" -o "$FUZZ_OBJ/fuzz_$t.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$FUZZ_OBJ/fuzz_$t.o" \
    "$FUZZ_OBJ"/src_*.o "$FUZZ_OBJ"/lib_*.o "$FUZZ_OBJ"/mayhem_*.o "$FUZZ_OBJ/lsan_off.o" \
    -o "$SRC/fuzz_$t"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link "$FUZZ_OBJ/standalone_main.o" "$FUZZ_OBJ/fuzz_$t.o" \
    "$FUZZ_OBJ"/src_*.o "$FUZZ_OBJ"/lib_*.o "$FUZZ_OBJ"/mayhem_*.o "$FUZZ_OBJ/lsan_off.o" \
    -o "$SRC/fuzz_$t-standalone"
done

# 3) Functional self-test with normal flags (no sanitizers), run by mayhem/test.sh.
TEST_OBJ="$SRC/mayhem/build/test"
rm -rf "$TEST_OBJ"
compile_all "$TEST_OBJ" -O1 $COVERAGE_FLAGS
$CXX $COMMON_FLAGS -O1 $COVERAGE_FLAGS mayhem/harness/selftest.cpp "$TEST_OBJ"/*.o \
  -o "$SRC/mayhem/build/selftest"

echo "built: $(for t in $TARGETS; do printf 'fuzz_%s ' "$t"; done) mayhem/build/selftest"
