#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <MAX30105.h>
#include "ppg.hpp"

class Sensor {
 public:
  static constexpr uint8_t address = 0x57;
  bool begin(uint8_t ledLevel) {
    if (!chip_.begin(Wire, I2C_SPEED_FAST, address)) return false;
    chip_.setup(ledLevel, 4, 2, 100, 411, 4096);
    chip_.disableFIFORollover();
    uint8_t settings[3];
    if (!read(0x08, settings, sizeof settings)) return false;
    // FIFO average / rollover, SpO2 mode, ADC range / rate / width.
    return (settings[0] & 0xf0) == 0x40 &&
           (settings[1] & 0xc7) == 0x03 &&
           (settings[2] & 0x7f) == 0x27 && clear();
  }
  bool clear() {
    Wire.beginTransmission(address);
    Wire.write(uint8_t(0x04));
    const uint8_t zeros[3]{};
    Wire.write(zeros, sizeof zeros);
    return Wire.endTransmission() == 0;
  }
  enum class Status { Ok, Overflow, BusError };
  template<class Consumer>
  Status poll(uint32_t gapMs, Consumer consume) {
    uint8_t pointers[3];
    if (!read(0x04, pointers, sizeof pointers)) return Status::BusError;
    if (ppg::fifoUnsafe(gapMs, pointers[1])) return Status::Overflow;
    uint8_t remaining = ppg::pending(pointers[0] & 31, pointers[2] & 31);
    while (remaining) {
      // Six bytes per sample. Keep each request within 30 bytes.
      const uint8_t count = remaining > 5 ? 5 : remaining;
      uint8_t bytes[30];
      if (!read(0x07, bytes, size_t(count) * 6)) return Status::BusError;
      for (uint8_t i = 0; i < count; ++i) consume(ppg::decodePair(bytes + i * 6));
      remaining -= count;
    }
    return Status::Ok;
  }
 private:
  bool read(uint8_t reg, uint8_t* out, size_t length) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(address, length) != length) return false;
    return Wire.readBytes(out, length) == length;
  }
  MAX30105 chip_;
};
