// Art-Net UDP packets (port 6454) into the vendored ArtnetWifi::read() (lib/ArtnetWifi)
// and ArtNetPlugin::onDmxFrame, through the ArtNet plugin's loop().
//
// Input: [universe] then one datagram. The universe byte is set the way the web GUI
// does it, via the {"event":"artnet"} websocket message.
#include "host_env.h"
#include <ESPAsyncWebServer.h>
#include <string>
#include <WiFiUdp.h>
#include "websocket.h"

extern AsyncWebSocket ws;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  if (size < 1)
    return 0;
  host_reset();
  host_set_plugin(HOST_PLUGIN_ARTNET);
  std::string msg = "{\"event\":\"artnet\",\"universe\":" + std::to_string(data[0]) + "}";
  AwsFrameInfo info = {};
  info.final = 1;
  info.len = msg.size();
  info.opcode = WS_TEXT;
  AsyncWebSocketClient client(1);
  onWsEvent(&ws, &client, WS_EVT_DATA, &info, (uint8_t *)&msg[0], msg.size());
  hostshim::udpQueuePacket(data + 1, size - 1);
  host_run_plugin_once();
  return 0;
}
