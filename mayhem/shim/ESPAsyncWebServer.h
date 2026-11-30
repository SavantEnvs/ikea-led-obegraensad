#pragma once
// Host stand-in for the parts of ESPAsyncWebServer the handlers use. A request carries
// the query/body parameters a harness parsed; responses are recorded, not sent.
#include <Arduino.h>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#define DEFAULT_MAX_WS_CLIENTS 8

typedef enum
{
  WS_EVT_CONNECT,
  WS_EVT_DISCONNECT,
  WS_EVT_PING,
  WS_EVT_PONG,
  WS_EVT_ERROR,
  WS_EVT_DATA
} AwsEventType;

#define WS_CONTINUATION 0x00
#define WS_TEXT 0x01
#define WS_BINARY 0x02

typedef struct
{
  uint8_t message_opcode;
  uint32_t num;
  uint8_t final;
  uint8_t masked;
  uint8_t opcode;
  uint64_t len;
  uint8_t mask[4];
  uint64_t index;
} AwsFrameInfo;

using AsyncWebSocketSharedBuffer = std::shared_ptr<std::vector<uint8_t>>;

class AsyncResponseStream
{
public:
  String body;
  size_t write(const uint8_t *d, size_t n)
  {
    body.concat((const char *)d, n);
    return n;
  }
  size_t write(uint8_t c)
  {
    body.concat((char)c);
    return 1;
  }
  size_t print(const String &s)
  {
    body += s;
    return s.length();
  }
  size_t print(const char *s)
  {
    body += s;
    return strlen(s);
  }
};

class AsyncWebServerResponse
{
};

class AsyncWebServerRequest
{
public:
  std::map<std::string, String> params;
  void *_tempObject = nullptr;
  int lastCode = 0;
  String lastBody;
  AsyncResponseStream *stream = nullptr;

  ~AsyncWebServerRequest()
  {
    free(_tempObject);
    delete stream;
  }
  bool hasArg(const char *name) const { return params.count(name) > 0; }
  bool hasParam(const char *name, bool = false) const { return hasArg(name); }
  String arg(const char *name) const
  {
    auto it = params.find(name);
    return it == params.end() ? String() : it->second;
  }
  String arg(const String &name) const { return arg(name.c_str()); }
  void send(int code, const char * = nullptr, const String &body = String())
  {
    lastCode = code;
    lastBody = body;
  }
  void send(int code, const char *type, const char *body) { send(code, type, String(body)); }
  void send(AsyncResponseStream *r)
  {
    lastCode = 200;
    if (r)
      lastBody = r->body;
  }
  AsyncResponseStream *beginResponseStream(const char *)
  {
    delete stream;
    stream = new AsyncResponseStream();
    return stream;
  }
};

class AsyncWebSocketClient
{
  uint32_t id_;

public:
  explicit AsyncWebSocketClient(uint32_t id = 1) : id_(id) {}
  uint32_t id() const { return id_; }
};

class AsyncWebSocket;
typedef std::function<void(AsyncWebSocket *, AsyncWebSocketClient *, AwsEventType, void *, uint8_t *, size_t)>
    AwsEventHandler;

class AsyncWebSocket
{
public:
  explicit AsyncWebSocket(const char *) {}
  void onEvent(AwsEventHandler h) { handler = h; }
  // Broadcasts are recorded so a test can read what the firmware sent.
  void textAll(const String &m) { lastText = m; }
  void textAll(const char *m) { lastText = m; }
  bool availableForWrite(uint32_t) { return true; }
  void binary(uint32_t, AsyncWebSocketSharedBuffer) {}
  void cleanupClients() {}
  AwsEventHandler handler;
  String lastText;
};

class AsyncWebServer
{
public:
  explicit AsyncWebServer(uint16_t) {}
  void addHandler(AsyncWebSocket *) {}
  void begin() {}
};
