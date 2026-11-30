#pragma once
#include <Arduino.h>
// The Weather plugin's outbound HTTPS client (fixed server, not an input surface here). The
// plugin is compiled so webhandler.cpp links, but it is never registered: every request fails.
#define HTTP_CODE_OK 200
class HTTPClient
{
public:
  void setTimeout(uint16_t) {}
  void useHTTP10(bool) {}
  int GET() { return -1; }
  String getStream() { return String(); }
  String getString() { return String(); }
  void end() {}
};
