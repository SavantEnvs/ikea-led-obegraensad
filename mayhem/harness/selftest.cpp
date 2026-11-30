// Behavioral self-test of the firmware's network handlers, built with normal flags by
// mayhem/build.sh and run by mayhem/test.sh. Each check feeds a known request through the
// real handler and asserts the resulting device state or response. Prints
// "PASS <name>" / "FAIL <name>" per check and "SUMMARY <passed> <failed>" at the end.
#include "host_env.h"
#include <ESPAsyncWebServer.h>
#include <WiFiUdp.h>
#include <cstdio>
#include <string>
#include <vector>
#include "brightness_schedule.h"
#include "config.h"
#include "messages.h"
#include "scheduler.h"
#include "screen.h"
#include "webhandler.h"
#include "websocket.h"

extern AsyncWebSocket ws;
static int passed = 0, failed = 0;

static void check(const char *name, bool ok)
{
  printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  (ok ? passed : failed)++;
}

static void ws_text(const std::string &msg, SYSTEM_STATUS status = NONE)
{
  AwsFrameInfo info = {};
  info.final = 1;
  info.len = msg.size();
  info.opcode = WS_TEXT;
  currentStatus = status;
  AsyncWebSocketClient client(1);
  std::vector<uint8_t> buf(msg.begin(), msg.end());
  onWsEvent(&ws, &client, WS_EVT_DATA, &info, buf.data(), buf.size());
  currentStatus = NONE;
}

static int lit_pixels()
{
  int n = 0;
  const uint8_t *b = Screen.getRenderBuffer();
  for (int i = 0; i < ROWS * COLS; i++)
    n += b[i] != 0;
  return n;
}

int main()
{
  // websocket: brightness event sets the base brightness and broadcasts it
  host_reset();
  ws_text("{\"event\":\"brightness\",\"brightness\":77}");
  check("ws_brightness_state", Screen.getBaseBrightness() == 77);
  check("ws_brightness_broadcast", host_ws_last_text().find("\"baseBrightness\":77") != std::string::npos);

  // websocket: rotate right twice -> 180 degrees
  host_reset();
  ws_text("{\"event\":\"rotate\",\"direction\":\"right\"}");
  ws_text("{\"event\":\"rotate\",\"direction\":\"right\"}");
  check("ws_rotate", Screen.currentRotation == 2);

  // websocket: message without "event" is ignored (no state change)
  host_reset();
  ws_text("{\"brightness\":5}");
  check("ws_no_event_ignored", Screen.getBaseBrightness() == 255);

  // websocket + Draw plugin: led event lights exactly that pixel
  host_reset();
  host_set_plugin(HOST_PLUGIN_DRAW);
  ws_text("{\"event\":\"clear\"}");
  ws_text("{\"event\":\"led\",\"index\":17,\"status\":1}");
  check("ws_draw_led", Screen.getRenderBuffer()[17] != 0 && lit_pixels() == 1);

  // websocket binary frame in WSBINARY mode replaces the frame buffer
  host_reset();
  {
    std::vector<uint8_t> frame(TOTAL_PIXELS);
    for (int i = 0; i < TOTAL_PIXELS; i++)
      frame[i] = (uint8_t)i;
    AwsFrameInfo info = {};
    info.final = 1;
    info.len = frame.size();
    info.opcode = WS_BINARY;
    currentStatus = WSBINARY;
    AsyncWebSocketClient client(1);
    onWsEvent(&ws, &client, WS_EVT_DATA, &info, frame.data(), frame.size());
    currentStatus = NONE;
    check("ws_binary_frame", Screen.getRenderBuffer()[200] == 200 && Screen.getRenderBuffer()[3] == 3);
  }

  // websocket + Animation plugin: an uploaded frame is drawn by loop()
  host_reset();
  host_set_plugin(HOST_PLUGIN_ANIMATION);
  ws_text("{\"event\":\"upload\",\"screens\":1,\"data\":[[255,255,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]]}");
  host_run_plugin_once();
  check("ws_animation_frame", lit_pixels() == 16);

  // websocket: brightness schedule configuration is stored and reported
  host_reset();
  ws_text("{\"event\":\"brightness-schedule\",\"enabled\":true,\"startTime\":\"21:30\",\"endTime\":\"06:15\",\"brightness\":12}");
  check("ws_brightness_schedule", host_ws_last_text().find("\"startTime\":\"21:30\"") != std::string::npos &&
                                      host_ws_last_text().find("\"endTime\":\"06:15\"") != std::string::npos);

  // GET /api/message: valid message is queued, scroll consumes it
  host_reset();
  {
    AsyncWebServerRequest r;
    r.params["text"] = "Hi";
    r.params["graph"] = "1,2,3";
    handleMessage(&r);
    check("http_message_ok", r.lastCode == 200 && host_message_count() == 1);
    Messages.scroll();
    check("http_message_scrolled", host_message_count() == 0);
  }
  // GET /api/message: invalid graph and range are rejected with 422
  host_reset();
  {
    AsyncWebServerRequest r;
    r.params["graph"] = "1,abc";
    handleMessage(&r);
    check("http_message_bad_graph", r.lastCode == 422 && host_message_count() == 0);
    AsyncWebServerRequest r2;
    r2.params["miny"] = "16";
    r2.params["maxy"] = "15";
    handleMessage(&r2);
    check("http_message_bad_range", r2.lastCode == 422 && host_message_count() == 0);
  }

  // POST /api/schedule
  host_reset();
  {
    AsyncWebServerRequest r;
    r.params["schedule"] = "[{\"pluginId\":2,\"duration\":5},{\"pluginId\":3,\"duration\":7}]";
    handleSetSchedule(&r);
    auto s = Scheduler.getSchedule();
    check("http_schedule", s.size() == 2 && s[0].pluginId == 2 && s[0].duration == 5000 && s[1].duration == 7000);
  }

  // POST /api/config body in two chunks, then GET /api/config reflects it
  host_reset();
  {
    std::string body = "{\"ntpServer\":\"ntp.example.org\",\"weatherLocation\":\"Oslo\"}";
    AsyncWebServerRequest r;
    handleSetConfigBody(&r, (uint8_t *)&body[0], 10, 0, body.size());
    handleSetConfigBody(&r, (uint8_t *)&body[10], body.size() - 10, 10, body.size());
    AsyncWebServerRequest g;
    handleGetConfig(&g);
    std::string out = g.lastBody.c_str();
    check("http_config", r.lastCode == 200 && out.find("ntp.example.org") != std::string::npos &&
                             out.find("Oslo") != std::string::npos);
  }

  // MQTT: rotation and light commands
  host_reset();
  {
    std::string base = host_mqtt_base_topic();
    std::string p = "180";
    host_mqtt_deliver(base + "/rotation/set", (const uint8_t *)p.data(), p.size());
    check("mqtt_rotation", Screen.currentRotation == 2);
    p = "{\"brightness\":10}";
    host_mqtt_deliver(base + "/light/set", (const uint8_t *)p.data(), p.size());
    check("mqtt_light", Screen.getBaseBrightness() == 10);
    p = "{\"text\":\"x\",\"id\":4}";
    host_mqtt_deliver(base + "/message/set", (const uint8_t *)p.data(), p.size());
    check("mqtt_message", host_message_count() == 1);
    p = "4";
    host_mqtt_deliver(base + "/message/remove", (const uint8_t *)p.data(), p.size());
    check("mqtt_message_remove", host_message_count() == 0);
  }

  // Art-Net DMX packet drives the pixels through the ArtNet plugin
  host_reset();
  host_set_plugin(HOST_PLUGIN_ARTNET);
  {
    std::vector<uint8_t> pkt = {'A', 'r', 't', '-', 'N', 'e', 't', 0, 0x00, 0x50, 0, 14, 1, 0, 1, 0, 1, 0};
    for (int i = 0; i < 256; i++)
      pkt.push_back(i < 10 ? 200 : 0);
    hostshim::udpQueuePacket(pkt.data(), pkt.size());
    host_run_plugin_once();
    check("artnet_dmx", lit_pixels() == 10);
  }

  printf("SUMMARY %d %d\n", passed, failed);
  return failed ? 1 : 0;
}
