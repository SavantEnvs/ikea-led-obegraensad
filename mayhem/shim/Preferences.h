#pragma once
#include <Arduino.h>
#include <map>
#include <vector>
// In-memory Preferences (NVS) store. hostshim::prefsClear() resets it between fuzz inputs.
namespace hostshim
{
void prefsClear();
std::map<std::string, std::vector<uint8_t>> &prefsStore();
}
class Preferences
{
  std::string ns_;
  std::string k(const char *key) const { return ns_ + "/" + key; }
  template <typename T> T getT(const char *key, T def)
  {
    auto &s = hostshim::prefsStore();
    auto it = s.find(k(key));
    if (it == s.end() || it->second.size() != sizeof(T))
      return def;
    T v;
    memcpy(&v, it->second.data(), sizeof(T));
    return v;
  }
  template <typename T> size_t putT(const char *key, T v)
  {
    auto &e = hostshim::prefsStore()[k(key)];
    e.assign((const uint8_t *)&v, (const uint8_t *)&v + sizeof(T));
    return sizeof(T);
  }

public:
  bool begin(const char *name, bool = false)
  {
    ns_ = name;
    return true;
  }
  void end() {}
  bool clear()
  {
    auto &s = hostshim::prefsStore();
    for (auto it = s.begin(); it != s.end();)
      it = it->first.rfind(ns_ + "/", 0) == 0 ? s.erase(it) : std::next(it);
    return true;
  }
  bool remove(const char *key) { return hostshim::prefsStore().erase(k(key)) > 0; }
  bool isKey(const char *key) { return hostshim::prefsStore().count(k(key)) > 0; }
  size_t putUChar(const char *key, uint8_t v) { return putT(key, v); }
  uint8_t getUChar(const char *key, uint8_t d = 0) { return getT(key, d); }
  size_t putChar(const char *key, int8_t v) { return putT(key, v); }
  int8_t getChar(const char *key, int8_t d = 0) { return getT(key, d); }
  size_t putBool(const char *key, bool v) { return putT(key, v); }
  bool getBool(const char *key, bool d = false) { return getT(key, d); }
  size_t putShort(const char *key, int16_t v) { return putT(key, v); }
  int16_t getShort(const char *key, int16_t d = 0) { return getT(key, d); }
  size_t putUShort(const char *key, uint16_t v) { return putT(key, v); }
  uint16_t getUShort(const char *key, uint16_t d = 0) { return getT(key, d); }
  size_t putInt(const char *key, int32_t v) { return putT(key, v); }
  int32_t getInt(const char *key, int32_t d = 0) { return getT(key, d); }
  size_t putUInt(const char *key, uint32_t v) { return putT(key, v); }
  uint32_t getUInt(const char *key, uint32_t d = 0) { return getT(key, d); }
  size_t putLong(const char *key, int32_t v) { return putT(key, v); }
  int32_t getLong(const char *key, int32_t d = 0) { return getT(key, d); }
  size_t putULong(const char *key, uint32_t v) { return putT(key, v); }
  uint32_t getULong(const char *key, uint32_t d = 0) { return getT(key, d); }
  size_t putFloat(const char *key, float v) { return putT(key, v); }
  float getFloat(const char *key, float d = 0) { return getT(key, d); }
  size_t putString(const char *key, const char *v)
  {
    auto &e = hostshim::prefsStore()[k(key)];
    e.assign((const uint8_t *)v, (const uint8_t *)v + strlen(v));
    return strlen(v);
  }
  size_t putString(const char *key, const String &v) { return putString(key, v.c_str()); }
  String getString(const char *key, const String &d = String())
  {
    auto &s = hostshim::prefsStore();
    auto it = s.find(k(key));
    if (it == s.end())
      return d;
    return String((const char *)it->second.data(), it->second.size());
  }
  size_t putBytes(const char *key, const void *v, size_t n)
  {
    auto &e = hostshim::prefsStore()[k(key)];
    e.assign((const uint8_t *)v, (const uint8_t *)v + n);
    return n;
  }
  size_t getBytesLength(const char *key)
  {
    auto &s = hostshim::prefsStore();
    auto it = s.find(k(key));
    return it == s.end() ? 0 : it->second.size();
  }
  size_t getBytes(const char *key, void *buf, size_t n)
  {
    auto &s = hostshim::prefsStore();
    auto it = s.find(k(key));
    if (it == s.end() || it->second.size() > n)
      return 0;
    memcpy(buf, it->second.data(), it->second.size());
    return it->second.size();
  }
};
