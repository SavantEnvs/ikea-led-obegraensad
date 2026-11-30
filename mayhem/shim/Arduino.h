// Host shim for the subset of the Arduino core this firmware uses (mayhem/ fuzz build only).
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>
#include <time.h>

using std::max;
using std::min;

#define PROGMEM
#define IRAM_ATTR
#define F(s) (reinterpret_cast<const __FlashStringHelper *>(s))
class __FlashStringHelper;
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define pgm_read_ptr(p) (*(void *const *)(p))
#define memcpy_P memcpy
#define strlen_P strlen
#define strcmp_P strcmp
#define strncmp_P strncmp
#define strcpy_P strcpy
#define PGM_P const char *

#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define MSBFIRST 1
#define LSBFIRST 0
#define DEC 10
#define HEX 16

#ifndef constrain
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#endif

typedef bool boolean;
typedef uint8_t byte;

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void yield();
inline void pinMode(int, int) {}
inline void noInterrupts() {}
inline void interrupts() {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return 0; }
long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);
inline long map(long x, long in_min, long in_max, long out_min, long out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
inline void configTzTime(const char *, const char *, const char * = nullptr, const char * = nullptr) {}

class String
{
  std::string s_;

public:
  String() = default;
  String(const char *c) : s_(c ? c : "") {}
  String(const char *c, size_t n) : s_(c, n) {}
  String(const std::string &s) : s_(s) {}
  String(const __FlashStringHelper *f) : s_(f ? reinterpret_cast<const char *>(f) : "") {}
  explicit String(char c) : s_(1, c) {}
  String(int v, unsigned char base = 10) { fromLong(v, base); }
  String(unsigned int v, unsigned char base = 10) { fromULong(v, base); }
  String(long v, unsigned char base = 10) { fromLong(v, base); }
  String(unsigned long v, unsigned char base = 10) { fromULong(v, base); }
  String(long long v) { s_ = std::to_string(v); }
  String(unsigned long long v) { s_ = std::to_string(v); }
  explicit String(float v, unsigned char d = 2) { fromDouble(v, d); }
  explicit String(double v, unsigned char d = 2) { fromDouble(v, d); }

  String &operator=(const char *c)
  {
    if (c)
      s_ = c;
    else
      s_.clear();
    return *this;
  }
  const char *c_str() const { return s_.c_str(); }
  unsigned int length() const { return s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  bool reserve(unsigned int n)
  {
    s_.reserve(n);
    return true;
  }
  bool concat(const char *c)
  {
    if (c)
      s_ += c;
    return true;
  }
  bool concat(const char *c, unsigned int n)
  {
    s_.append(c, n);
    return true;
  }
  bool concat(const String &o)
  {
    s_ += o.s_;
    return true;
  }
  bool concat(char c)
  {
    s_ += c;
    return true;
  }
  String &operator+=(const String &o) { s_ += o.s_; return *this; }
  String &operator+=(const char *c) { if (c) s_ += c; return *this; }
  String &operator+=(char c) { s_ += c; return *this; }
  String &operator+=(int v) { s_ += std::to_string(v); return *this; }
  String &operator+=(unsigned int v) { s_ += std::to_string(v); return *this; }
  String &operator+=(long v) { s_ += std::to_string(v); return *this; }
  String &operator+=(unsigned long v) { s_ += std::to_string(v); return *this; }

  friend String operator+(const String &a, const String &b) { return String(a.s_ + b.s_); }
  friend String operator+(const String &a, const char *b) { return String(a.s_ + (b ? b : "")); }
  friend String operator+(const char *a, const String &b) { return String((a ? a : "") + b.s_); }
  friend String operator+(const String &a, char b) { return String(a.s_ + b); }
  friend String operator+(const String &a, int b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, unsigned int b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, long b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, unsigned long b) { return String(a.s_ + std::to_string(b)); }

  bool operator==(const String &o) const { return s_ == o.s_; }
  bool operator==(const char *c) const { return s_ == (c ? c : ""); }
  bool operator!=(const String &o) const { return s_ != o.s_; }
  bool operator!=(const char *c) const { return !(*this == c); }
  bool operator<(const String &o) const { return s_ < o.s_; }
  bool equals(const String &o) const { return s_ == o.s_; }
  bool equalsIgnoreCase(const String &o) const { return strcasecmp(s_.c_str(), o.s_.c_str()) == 0 && s_.size() == o.s_.size(); }
  bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0; }
  bool endsWith(const String &p) const
  {
    return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0;
  }
  char charAt(unsigned int i) const { return i < s_.size() ? s_[i] : 0; }
  char operator[](unsigned int i) const { return i < s_.size() ? s_[i] : 0; }
  int indexOf(char c, unsigned int from = 0) const
  {
    size_t p = s_.find(c, from);
    return p == std::string::npos ? -1 : (int)p;
  }
  int indexOf(const String &c, unsigned int from = 0) const
  {
    size_t p = s_.find(c.s_, from);
    return p == std::string::npos ? -1 : (int)p;
  }
  int lastIndexOf(char c) const
  {
    size_t p = s_.rfind(c);
    return p == std::string::npos ? -1 : (int)p;
  }
  String substring(unsigned int from) const { return from >= s_.size() ? String() : String(s_.substr(from)); }
  String substring(unsigned int from, unsigned int to) const
  {
    if (from > to)
      std::swap(from, to);
    if (from >= s_.size())
      return String();
    return String(s_.substr(from, std::min<size_t>(to, s_.size()) - from));
  }
  void replace(const String &a, const String &b)
  {
    if (a.s_.empty())
      return;
    size_t p = 0;
    while ((p = s_.find(a.s_, p)) != std::string::npos)
    {
      s_.replace(p, a.s_.size(), b.s_);
      p += b.s_.size();
    }
  }
  void toLowerCase()
  {
    for (auto &c : s_)
      c = (char)tolower((unsigned char)c);
  }
  void toUpperCase()
  {
    for (auto &c : s_)
      c = (char)toupper((unsigned char)c);
  }
  void trim()
  {
    size_t b = 0, e = s_.size();
    while (b < e && isspace((unsigned char)s_[b]))
      b++;
    while (e > b && isspace((unsigned char)s_[e - 1]))
      e--;
    s_ = s_.substr(b, e - b);
  }
  // Arduino's String::toInt() is atol(); kept identical so overflow behaves the same.
  long toInt() const { return atol(s_.c_str()); }
  float toFloat() const { return (float)atof(s_.c_str()); }
  double toDouble() const { return atof(s_.c_str()); }

private:
  void fromLong(long v, unsigned char base)
  {
    char buf[72];
    if (base == 16)
      snprintf(buf, sizeof buf, "%lx", v);
    else
      snprintf(buf, sizeof buf, "%ld", v);
    s_ = buf;
  }
  void fromULong(unsigned long v, unsigned char base)
  {
    char buf[72];
    if (base == 16)
      snprintf(buf, sizeof buf, "%lx", v);
    else
      snprintf(buf, sizeof buf, "%lu", v);
    s_ = buf;
  }
  void fromDouble(double v, unsigned char d)
  {
    char buf[64];
    snprintf(buf, sizeof buf, "%.*f", d, v);
    s_ = buf;
  }
};

// Printing is a no-op on the host: the fuzzer must not spend time on logging.
class HardwareSerial
{
public:
  void begin(unsigned long) {}
  template <typename T> size_t print(const T &) { return 0; }
  template <typename T> size_t print(const T &, int) { return 0; }
  template <typename T> size_t println(const T &) { return 0; }
  template <typename T> size_t println(const T &, int) { return 0; }
  size_t println() { return 0; }
  size_t printf(const char *, ...) { return 0; }
  void flush() {}
};
extern HardwareSerial Serial;

class IPAddress
{
public:
  uint8_t b[4] = {0, 0, 0, 0};
  IPAddress() = default;
  IPAddress(uint8_t a, uint8_t c, uint8_t d, uint8_t e) : b{a, c, d, e} {}
  String toString() const
  {
    char buf[20];
    snprintf(buf, sizeof buf, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return String(buf);
  }
  bool fromString(const char *) { return true; }
  uint8_t operator[](int i) const { return b[i & 3]; }
};

class EspClass
{
public:
  void restart() {}
  String getResetReason() { return String("host"); }
  uint32_t getFreeHeap() { return 100000; }
  uint32_t getMinFreeHeap() { return 100000; }
  uint32_t getHeapSize() { return 300000; }
  uint32_t getMaxAllocHeap() { return 100000; }
  const char *getSdkVersion() { return "host"; }
  const char *getChipModel() { return "host"; }
  uint32_t getCpuFreqMHz() { return 240; }
  uint32_t getFlashChipSize() { return 4 * 1024 * 1024; }
  uint32_t getSketchSize() { return 0; }
  uint32_t getFreeSketchSpace() { return 0; }
};
extern EspClass ESP;
