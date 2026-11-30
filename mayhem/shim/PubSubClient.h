#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <functional>
// PubSubClient stand-in: "connects" immediately and hands the message callback to the harness.
#define MQTT_CALLBACK_SIGNATURE std::function<void(char *, uint8_t *, unsigned int)> callback
namespace hostshim
{
extern std::function<void(char *, uint8_t *, unsigned int)> mqttCallback;
}
class PubSubClient
{
  bool connected_ = false;

public:
  PubSubClient() = default;
  explicit PubSubClient(WiFiClient &) {}
  PubSubClient &setServer(const char *, uint16_t) { return *this; }
  PubSubClient &setCallback(MQTT_CALLBACK_SIGNATURE)
  {
    hostshim::mqttCallback = callback;
    return *this;
  }
  bool setBufferSize(uint16_t) { return true; }
  PubSubClient &setSocketTimeout(uint16_t) { return *this; }
  bool connect(const char *, const char *, const char *, const char *, uint8_t, bool, const char *)
  {
    connected_ = true;
    return true;
  }
  void disconnect() { connected_ = false; }
  bool connected() { return connected_; }
  int state() { return connected_ ? 0 : -1; }
  bool publish(const char *, const char *, bool = false) { return true; }
  bool subscribe(const char *) { return true; }
  bool loop() { return connected_; }
};
