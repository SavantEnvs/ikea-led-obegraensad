// Force-included into every firmware TU of the host build (-include host_prelude.h).
// The firmware selects pins and the WiFi header per board (ESP32 / ESP8266); the host build
// is neither, so it supplies what those board branches would.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#define PIN_ENABLE 26
#define PIN_DATA 27
#define PIN_CLOCK 14
#define PIN_LATCH 12
#define PIN_BUTTON 16
