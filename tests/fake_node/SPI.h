// The SPI bus with a pretend IIS3DWB on it (see fake_chip.h).
#pragma once
#include "Arduino.h"
enum { MSBFIRST, SPI_MODE3 };
struct SPISettings { SPISettings(uint32_t, int, int) {} };
struct FakeSpi {
  void begin() {}
  void beginTransaction(SPISettings) {}
  void endTransaction() {}
  void transfer(const void* out, void* in, size_t size);
};
extern FakeSpi SPI;
