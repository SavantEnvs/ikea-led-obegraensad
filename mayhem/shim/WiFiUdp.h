#pragma once
#include <Arduino.h>
#include <vector>
// UDP socket fed from a process-global packet queue, so a harness can deliver datagrams.
namespace hostshim
{
void udpQueuePacket(const uint8_t *data, size_t len);
bool udpNextPacket(std::vector<uint8_t> &out);
}
class WiFiUDP
{
  std::vector<uint8_t> cur_;
  size_t pos_ = 0;

public:
  uint8_t begin(uint16_t) { return 1; }
  void stop() {}
  int parsePacket()
  {
    pos_ = 0;
    if (!hostshim::udpNextPacket(cur_))
      cur_.clear();
    return (int)cur_.size();
  }
  IPAddress remoteIP() { return IPAddress(192, 168, 0, 3); }
  uint16_t remotePort() { return 6454; }
  int read(uint8_t *buf, size_t len)
  {
    size_t n = std::min(len, cur_.size() - pos_);
    memcpy(buf, cur_.data() + pos_, n);
    pos_ += n;
    return (int)n;
  }
  int read(char *buf, size_t len) { return read((uint8_t *)buf, len); }
  int beginPacket(const char *, uint16_t) { return 1; }
  int beginPacket(IPAddress, uint16_t) { return 1; }
  size_t write(const uint8_t *, size_t n) { return n; }
  int endPacket() { return 1; }
};
