// The REST endpoints that take JSON: POST /api/schedule (handleSetSchedule ->
// PluginScheduler::setScheduleByJSONString), POST /api/config body (handleSetConfigBody
// -> Config::fromJson/save), POST /api/brightness/schedule body
// (handleSetBrightnessScheduleBody -> BrightnessSchedule::configureFromJson); then the
// code that consumes what was stored (scheduler/brightness update, config readback).
//
// Input: [handler selector][chunk split] body. Bodies arrive as up to two chunks, like
// a TCP stream the server splits, through accumulateRequestBody().
#include "host_env.h"
#include <ESPAsyncWebServer.h>
#include "brightness_schedule.h"
#include "config.h"
#include "scheduler.h"
#include "webhandler.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  if (size < 2)
    return 0;
  host_reset();
  const uint8_t sel = data[0] % 3;
  const uint8_t split = data[1];
  data += 2;
  size -= 2;
  AsyncWebServerRequest request;
  if (sel == 0)
  {
    request.params["schedule"] = String(reinterpret_cast<const char *>(data), size);
    handleSetSchedule(&request);
  }
  else
  {
    // the server always hands the body callback a valid buffer, even for an empty body
    std::vector<uint8_t> body(data, data + size);
    body.reserve(size + 1);
    size_t first = size ? (split % (size + 1)) : 0;
    auto handler = sel == 1 ? handleSetConfigBody : handleSetBrightnessScheduleBody;
    if (first == 0 || first == size)
      handler(&request, body.data() ? body.data() : (uint8_t *)"", size, 0, size);
    else
    {
      handler(&request, body.data(), first, 0, size);
      handler(&request, body.data() + first, size - first, first, size);
    }
  }
  Scheduler.update();
  ScheduledBrightness.update();
  AsyncWebServerRequest readback;
  handleGetConfig(&readback);
  host_run_plugin_once();
  host_clear_messages();
  return 0;
}
