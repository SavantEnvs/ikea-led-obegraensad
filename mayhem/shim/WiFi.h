#pragma once
#include <Arduino.h>
#define WL_CONNECTED 3
class WiFiClass
{
public:
  int status() { return WL_CONNECTED; }
  String macAddress() { return String("AA:BB:CC:DD:EE:FF"); }
  int RSSI() { return -50; }
  IPAddress localIP() { return IPAddress(192, 168, 0, 2); }
  String SSID() { return String("host"); }
  const char *getHostname() { return "ikea-led"; }
};
extern WiFiClass WiFi;
class WiFiClient
{
public:
  bool connected() { return false; }
};
