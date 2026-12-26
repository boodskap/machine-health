// ST's IIS3DWB vibration chip on SPI: 26667 samples a second in three directions, taken through the
// chip's own memory (512 samples, 19 ms). Register names and bits as in ST's own driver.
// Include it after sensor_node.h, which has the board's clock.
#pragma once
#include <Arduino.h>
#include <SPI.h>

#include "vibration_math.h"

class Iis3dwb {
 public:
  explicit Iis3dwb(uint8_t chipSelect) : cs_(chipSelect) {}

  // Keeps the chip off the bus that it shares with the radio. Call it before anything else.
  void release() {
    digitalWrite(cs_, HIGH);
    pinMode(cs_, OUTPUT);
    digitalWrite(cs_, HIGH);
  }

  // False if it isn't there. The chip rests afterwards.
  bool begin() {
    if (read(WHO_AM_I) != 0x7B) return false;
    write(CTRL3_C, 0x01);  // start afresh
    for (int i = 0; i < 20 && (read(CTRL3_C) & 0x01); i++) delay(1);
    // Without this it would take the radio's traffic on the same wires for I2C messages
    write(CTRL4_C, 0x04);
    write(CTRL3_C, 0x44);  // whole values only, and count up the address
    write(FIFO_CTRL3, 0x0A);  // acceleration into the memory at full speed
    write(FIFO_CTRL4, 0x00);
    return read(CTRL4_C) == 0x04 && read(CTRL3_C) == 0x44 && read(FIFO_CTRL3) == 0x0A;
  }

  // Takes 1.4 s. False if the chip did not answer or samples were lost.
  bool measure(vibration::Meter& meter) {
    if (!begin()) return false;
    write(CTRL1_XL, 0xA4);  // on, up to 16 g
    delay(10);
    write(FIFO_CTRL4, 0x06);  // start the memory
    const bool good = collect(meter);
    write(FIFO_CTRL4, 0x00);
    write(CTRL1_XL, 0x00);  // rest: a few millionths of an ampere
    return good;
  }

 private:
  enum Register : uint8_t {
    FIFO_CTRL3 = 0x09, FIFO_CTRL4 = 0x0A, WHO_AM_I = 0x0F, CTRL1_XL = 0x10, CTRL3_C = 0x12, CTRL4_C = 0x13,
    FIFO_STATUS1 = 0x3A, FIFO_DATA_OUT_TAG = 0x78,
  };
  static constexpr float G_PER_STEP = 0.000488f;
  static constexpr int WORD = 7;       // a tag and three values of two bytes
  static constexpr int AT_ONCE = 64;   // samples in one transfer

  bool collect(vibration::Meter& meter) {
    static uint8_t in[1 + AT_ONCE * WORD];
    const uint32_t start = millis();
    while (!meter.done()) {
      if (millis() - start > 3000) return false;  // it should take half of that
      uint8_t status[3];
      transfer(FIFO_STATUS1 | READ, status, sizeof(status));
      if (status[2] & 0x48) return false;  // full: samples were lost
      int waiting = status[1] | (status[2] & 0x03) << 8;
      if (waiting < AT_ONCE) {
        delay(1);
        continue;
      }
      while (waiting > 0 && !meter.done()) {
        const int count = waiting < AT_ONCE ? waiting : AT_ONCE;
        transfer(FIFO_DATA_OUT_TAG | READ, in, 1 + count * WORD);
        waiting -= count;
        for (int i = 0; i < count && !meter.done(); i++) {
          const uint8_t* w = in + 1 + i * WORD;
          if (w[0] >> 3 != 0x02) return false;  // not an acceleration: the bus is disturbed
          const int16_t raw[3] = {static_cast<int16_t>(w[1] | w[2] << 8), static_cast<int16_t>(w[3] | w[4] << 8),
                                  static_cast<int16_t>(w[5] | w[6] << 8)};
          meter.add(raw, G_PER_STEP);
        }
      }
    }
    return true;
  }

  static constexpr uint8_t READ = 0x80;

  // Sends the address, and then reads the rest of `data` (its first byte means nothing)
  void transfer(uint8_t address, uint8_t* data, size_t size) {
    memset(data, 0, size);
    data[0] = address;
    select();
    SPI.transfer(data, data, size);
    deselect();
  }
  uint8_t read(uint8_t address) {
    uint8_t d[2];
    transfer(address | READ, d, sizeof(d));
    return d[1];
  }
  void write(uint8_t address, uint8_t value) {
    uint8_t d[2] = {address, value};
    select();
    SPI.transfer(d, d, sizeof(d));
    deselect();
  }
  // The chip takes 10 MHz. 4 MHz is quick enough and kinder to a metre of cable.
  void select() {
    SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE3));
    digitalWrite(cs_, LOW);
  }
  void deselect() {
    digitalWrite(cs_, HIGH);
    SPI.endTransaction();
  }

  uint8_t cs_;
};
