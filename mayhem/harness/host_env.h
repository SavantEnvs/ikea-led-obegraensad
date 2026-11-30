// Shared host environment for the ikea-led-obegraensad fuzz harnesses and self-test.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

// Puts the firmware into the state main.cpp's setup() leaves it in (fresh storage,
// default config, Draw/Animation/ArtNet plugins registered, MQTT connected), discarding
// everything a previous input changed.
void host_reset();
// Loop body of the firmware's screen task: the active plugin's loop() plus a present().
void host_run_plugin_once();
// Drops every queued scrolling message (they are otherwise kept across inputs).
void host_clear_messages();
// Number of queued messages.
size_t host_message_count();
// Feeds one MQTT message through the callback the firmware registered with PubSubClient.
void host_mqtt_deliver(const std::string &topic, const uint8_t *data, size_t len);
// Base topic the firmware subscribed under.
std::string host_mqtt_base_topic();
// Last text the firmware broadcast on the websocket.
std::string host_ws_last_text();
// Activates a registered plugin by id (as the web GUI / button do).
bool host_set_plugin(int id);
extern const int HOST_PLUGIN_DRAW, HOST_PLUGIN_ANIMATION, HOST_PLUGIN_ARTNET;
