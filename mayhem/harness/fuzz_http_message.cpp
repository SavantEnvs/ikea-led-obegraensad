// GET /api/message (handleMessage in src/webhandler.cpp) with the fuzz input as the
// query string, then the message display: Messages.scroll() -> Screen scrollText
// (fonts, UTF-8) / scrollGraph.
#include "fuzz_common.h"
#include "host_env.h"
#include <ESPAsyncWebServer.h>
#include "messages.h"
#include "webhandler.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  host_reset();
  AsyncWebServerRequest request;
  for (auto &kv : parse_query(data, size))
    request.params[kv.first] = String(kv.second.c_str(), kv.second.size());
  handleMessage(&request);
  Messages.scroll();
  host_clear_messages();
  return 0;
}
