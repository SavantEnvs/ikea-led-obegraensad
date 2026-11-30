// Globals the Arduino/ESP stand-ins in mayhem/shim need, plus per-input reset of the
// firmware's singletons. The firmware sources themselves are compiled unmodified.
#include <ArduinoJson.h>
#include <functional>
#include <map>
#include <new>
#include <deque>
#include <vector>
#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESPAsyncWebServer.h>

// Reset needs the singletons' private constructors; this TU only re-runs them.
#define private public
#include "PluginManager.h"
#include "brightness_schedule.h"
#include "config.h"
#include "messages.h"
#include "mqtt.h"
#include "scheduler.h"
#include "screen.h"
#include "plugins/AnimationPlugin.h"
#include "plugins/ArtNet.h"
#include "plugins/DrawPlugin.h"
#include "plugins/WeatherPlugin.h"
#undef private
#include "host_env.h"

HardwareSerial Serial;
SPIClass SPI;
WiFiClass WiFi;
EspClass ESP;

// main.cpp globals (main.cpp itself drives hardware and is not compiled).
PluginManager pluginManager;
volatile SYSTEM_STATUS currentStatus = NONE;
extern AsyncWebSocket ws;

// Virtual clock: delay() advances it instead of sleeping, so scrolling and animations
// run at full speed but see the time they expect.
static unsigned long g_millis = 0;
unsigned long millis() { return g_millis; }
unsigned long micros() { return g_millis * 1000UL; }
void delay(unsigned long ms) { g_millis += ms; }
void yield() {}
static uint32_t g_rand = 1;
static uint32_t next_rand()
{
  g_rand = g_rand * 1103515245u + 12345u;
  return g_rand >> 1;
}
long random(long max) { return max <= 0 ? 0 : (long)(next_rand() % (uint32_t)max); }
long random(long min, long max) { return max <= min ? min : min + random(max - min); }
void randomSeed(unsigned long s) { g_rand = (uint32_t)s; }

namespace hostshim
{
static std::map<std::string, std::vector<uint8_t>> g_prefs;
std::map<std::string, std::vector<uint8_t>> &prefsStore() { return g_prefs; }
void prefsClear() { g_prefs.clear(); }
static std::deque<std::vector<uint8_t>> g_udp;
void udpQueuePacket(const uint8_t *d, size_t n) { g_udp.emplace_back(d, d + n); }
bool udpNextPacket(std::vector<uint8_t> &out)
{
  if (g_udp.empty())
    return false;
  out.swap(g_udp.front());
  g_udp.pop_front();
  return true;
}
std::function<void(char *, uint8_t *, unsigned int)> mqttCallback;
} // namespace hostshim


const int HOST_PLUGIN_DRAW = 1, HOST_PLUGIN_ANIMATION = 2, HOST_PLUGIN_ARTNET = 3;

template <typename T> static void rebuild(T &obj)
{
  obj.~T();
  new (&obj) T();
}

void host_reset()
{
  g_millis = 1000;
  g_rand = 1;
  hostshim::prefsClear();
  hostshim::g_udp.clear();
  currentStatus = NONE;

  rebuild(Messages);
  rebuild(Scheduler);
  rebuild(ScheduledBrightness);
  rebuild(Screen);
  rebuild(config);

  for (Plugin *p : pluginManager.plugins)
    delete p;
  rebuild(pluginManager);

  // main.cpp setup() order
  Screen.setup();
  config.begin();
  initMqtt();
  pluginManager.addPlugin(new DrawPlugin());
  pluginManager.addPlugin(new AnimationPlugin());
  pluginManager.addPlugin(new ArtNetPlugin());
  pluginManager.init();
  ScheduledBrightness.init();
  Scheduler.init();
  pluginManager.setActivePluginById(HOST_PLUGIN_DRAW);

  // Bring MQTT up the way mqttLoop() does once a broker is configured.
  config.fromJson(String("{\"mqttEnabled\":true,\"mqttHost\":\"broker\",\"mqttTopic\":\"obegraensad\"}"));
  mqttReconfigure();
  mqttLoop();
  ws.lastText = String();
}

void host_run_plugin_once() { pluginManager.runActivePlugin(); }

void host_clear_messages()
{
  for (Message *m : Messages.activeMessages)
    Messages.messagePool.release(m);
  Messages.activeMessages.clear();
}

size_t host_message_count() { return Messages.activeMessages.size(); }

void host_mqtt_deliver(const std::string &topic, const uint8_t *data, size_t len)
{
  if (!hostshim::mqttCallback)
    return;
  std::vector<char> t(topic.begin(), topic.end());
  t.push_back('\0');
  std::vector<uint8_t> payload(data, data + len);
  hostshim::mqttCallback(t.data(), payload.data(), (unsigned int)len);
}

std::string host_mqtt_base_topic() { return config.getMqttTopic().c_str(); }
std::string host_ws_last_text() { return ws.lastText.c_str(); }

bool host_set_plugin(int id) { return pluginManager.setActivePluginById(id); }
