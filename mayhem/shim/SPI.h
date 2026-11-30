#pragma once
#include <Arduino.h>
#define SPI_MODE0 0
struct SPISettings
{
  SPISettings(uint32_t, uint8_t, uint8_t) {}
};
class SPIClass
{
public:
  void begin(int = -1, int = -1, int = -1, int = -1) {}
  void pins(int, int, int, int) {}
  void beginTransaction(const SPISettings &) {}
  void writeBytes(const uint8_t *, uint32_t) {}
};
extern SPIClass SPI;
