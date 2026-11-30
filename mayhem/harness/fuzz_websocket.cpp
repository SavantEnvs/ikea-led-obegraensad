// Websocket frames into onWsEvent() (src/websocket.cpp): ArduinoJson parse, event
// dispatch, plugin websocket hooks (Draw/Animation/ArtNet), brightness schedule,
// screen setters; then one iteration of the active plugin's loop().
//
// Input: [plugin selector] then frames, each [ctrl][len lo][len hi][len bytes].
// ctrl bit0: binary frame (else text); bit1: device is in WSBINARY mode (set by the
// web GUI's binary streaming) when the frame arrives.
#include "host_env.h"
#include <ESPAsyncWebServer.h>
#include <vector>
#include "constants.h"
#include "websocket.h"

extern AsyncWebSocket ws;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  if (size < 1)
    return 0;
  host_reset();
  const int plugins[] = {HOST_PLUGIN_DRAW, HOST_PLUGIN_ANIMATION, HOST_PLUGIN_ARTNET};
  host_set_plugin(plugins[data[0] % 3]);
  size_t pos = 1;
  AsyncWebSocketClient client(1);
  while (pos + 3 <= size)
  {
    const uint8_t ctrl = data[pos];
    size_t len = data[pos + 1] | (data[pos + 2] << 8);
    pos += 3;
    if (len > size - pos)
      len = size - pos;
    // the library hands the handler its own copy of the payload
    std::vector<uint8_t> frame(data + pos, data + pos + len);
    pos += len;
    AwsFrameInfo info = {};
    info.final = 1;
    info.index = 0;
    info.len = len;
    info.opcode = (ctrl & 1) ? WS_BINARY : WS_TEXT;
    info.message_opcode = info.opcode;
    currentStatus = (ctrl & 2) ? WSBINARY : NONE;
    onWsEvent(&ws, &client, WS_EVT_DATA, &info, frame.data(), frame.size());
  }
  currentStatus = NONE;
  host_run_plugin_once();
  host_clear_messages();
  return 0;
}
