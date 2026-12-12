#pragma once
#include "ppg.hpp"
#include <algorithm>
#include <limits>
#include "maxim_algorithm.hpp"

class Measurement {
 public:
  bool ingest(ppg::Pair sample) {
    present_ = contact_.update(sample.ir);
    clipped = sample.ir >= 260000 || sample.red >= 260000 || !sample.red;
    if (!present_ || clipped) {
      clearWindow();
      return false;
    }
    if (!window_.push(sample)) return false;
    uint32_t red[ppg::windowSize], ir[ppg::windowSize];
    window_.copy(red, ir);
    static_assert(maxim::samplesPerSecond == ppg::sampleRate && maxim::sampleCount == ppg::windowSize,
                  "Algorithm and FIFO sample rate must agree");
    // Maxim uses signed 32-bit AC * DC products. Exclude windows that
    // can overflow those products during clipping or a large motion spike.
    const auto redBounds = std::minmax_element(red, red + ppg::windowSize);
    const auto irBounds = std::minmax_element(ir, ir + ppg::windowSize);
    constexpr uint64_t limit = 2147483647;
    if (uint64_t(*redBounds.second - *redBounds.first) * *irBounds.second > limit ||
        uint64_t(*irBounds.second - *irBounds.first) * *redBounds.second > limit) {
      clearWindow();
      return false;
    }
    int8_t validBpm = 0, validSpo2 = 0;
    maxim::maxim_heart_rate_and_oxygen_saturation(ir, ppg::windowSize, red,
        &result.spo2, &validSpo2, &result.bpm, &validBpm);
    result.bpmValid = validBpm == 1 && result.bpm > 0;
    result.spo2Valid = validSpo2 == 1 && result.spo2 > 0 && result.spo2 <= 100;
    algorithmBpmValid = validBpm;
    algorithmSpo2Valid = validSpo2;
    return true;
  }
  void reset() { contact_.reset(); present_ = clipped = false; clearWindow(); }
  size_t count() const { return window_.count(); }
  bool hasContact() const { return present_; }
  static constexpr uint32_t onThreshold = 12000, offThreshold = 9000;
  ppg::Result result;
  int8_t algorithmBpmValid = 0;
  int8_t algorithmSpo2Valid = 0;
  bool clipped = false;
 private:
  void clearWindow() {
    window_.reset();
    result = {};
    algorithmBpmValid = algorithmSpo2Valid = 0;
  }
  ppg::Contact contact_{onThreshold, offThreshold};
  ppg::Window window_;
  bool present_ = false;
};
