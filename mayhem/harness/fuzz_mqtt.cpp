// MQTT messages into the callback src/mqtt.cpp registers with PubSubClient (onMessage):
// light JSON, plugin names, schedule, night mode, rotation, message JSON with graph,
// then the message display (Messages.scroll()).
//
// Input: [topic selector] payload. The selector picks one of the topics the firmware
// subscribes to.
#include "host_env.h"
#include "messages.h"
#include "scheduler.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  if (size < 1)
    return 0;
  static const char *const commands[] = {"light/set",   "plugin/set",   "next/set",
                                         "schedule/set", "night/set",   "rotation/set",
                                         "message/set", "message/remove"};
  const size_t n = sizeof(commands) / sizeof(commands[0]);
  host_reset();
  const uint8_t sel = data[0];
  std::string topic;
  if (sel % (n + 1) == n)
    topic = "homeassistant/status";
  else
    topic = host_mqtt_base_topic() + "/" + commands[sel % (n + 1)];
  host_mqtt_deliver(topic, data + 1, size - 1);
  Messages.scroll();
  Scheduler.update();
  host_run_plugin_once();
  host_clear_messages();
  return 0;
}
