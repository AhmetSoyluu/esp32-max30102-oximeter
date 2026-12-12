#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>

namespace ppg {
constexpr size_t sampleRate = 25;
constexpr size_t windowSize = 4 * sampleRate;
constexpr uint32_t adcMask = 0x3ffff;
struct Pair { uint32_t red; uint32_t ir; };

inline uint32_t decodeChannel(const uint8_t* bytes) {
  return ((uint32_t(bytes[0]) << 16) | (uint32_t(bytes[1]) << 8) | bytes[2]) & adcMask;
}
inline Pair decodePair(const uint8_t* bytes) {
  return {decodeChannel(bytes), decodeChannel(bytes + 3)};
}
inline uint8_t pending(uint8_t write, uint8_t read) {
  return (write + 32 - read) & 31;
}
inline bool fifoUnsafe(uint32_t gapMs, uint8_t overflow) {
  // Avoid ambiguous equal pointers after a long pause, even before an overflow is counted.
  return gapMs >= 1000 || (overflow & 31) != 0;
}
struct Result {
  int32_t bpm = 0;
  int32_t spo2 = 0;
  bool bpmValid = false;
  bool spo2Valid = false;
};
enum class View { NoFinger, Filling, Weak, Partial, Valid };
inline View view(bool contact, size_t count, const Result& result) {
  if (!contact) return View::NoFinger;
  if (count < windowSize) return View::Filling;
  if (result.bpmValid && result.spo2Valid) return View::Valid;
  if (result.bpmValid || result.spo2Valid) return View::Partial;
  return View::Weak;
}

class Window {
 public:
  void reset() { write_ = count_ = sinceCalculation_ = 0; }
  bool push(Pair sample) {
    pairs_[write_] = sample;
    write_ = (write_ + 1) % windowSize;
    if (count_ < windowSize) {
      ++count_;
      return count_ == windowSize;
    }
    if (++sinceCalculation_ < sampleRate) return false;
    sinceCalculation_ = 0;
    return true;
  }
  size_t count() const { return count_; }
  void copy(uint32_t* red, uint32_t* ir) const {
    const size_t start = count_ == windowSize ? write_ : 0;
    for (size_t i = 0; i < count_; ++i) {
      const Pair& sample = pairs_[(start + i) % windowSize];
      red[i] = sample.red;
      ir[i] = sample.ir;
    }
  }
 private:
  std::array<Pair, windowSize> pairs_{};
  size_t write_ = 0;
  size_t count_ = 0;
  size_t sinceCalculation_ = 0;
};

class Contact {
 public:
  // Breakout-dependent thresholds, in 18-bit counts. Tune with the raw plot.
  explicit Contact(uint32_t on = 12000, uint32_t off = 9000) : on_(on), off_(off) {}
  bool update(uint32_t ir) {
    if (present_ && ir < off_) reset();
    if (!present_) {
      if (ir < on_) count_ = 0;
      else if (++count_ == 5) present_ = true;
    }
    return present_;
  }
  void reset() { count_ = 0; present_ = false; }
 private:
  uint32_t on_, off_;
  unsigned count_ = 0;
  bool present_ = false;
};

// Second-order Butterworth sections in cascade. The two cutoff
// frequencies describe the individual sections, at 25 samples/s.
class Butterworth {
 public:
  float push(float value) { return low_.step(high_.step(value)); }
 private:
  struct Section {
    float b0, b1, b2, a1, a2;
    float z1 = 0, z2 = 0;
    Section(float hz, bool highPass) {
      const float k = std::tan(3.14159265359f * hz / sampleRate);
      const float norm = 1 / (1 + 1.41421356237f * k + k * k);
      b0 = (highPass ? 1 : k * k) * norm;
      b1 = (highPass ? -2 : 2) * b0;
      b2 = b0;
      a1 = 2 * (k * k - 1) * norm;
      a2 = (1 - 1.41421356237f * k + k * k) * norm;
    }
    float step(float x) {
      const float y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
  };
  Section high_{0.5f, true};
  Section low_{4.0f, false};
};

class Baseline {
 public:
  float push(float x) {
    if (!ready_) { dc_ = x; ready_ = true; }
    dc_ += (x - dc_) / 25;
    return x - dc_;
  }
 private:
  float dc_ = 0;
  bool ready_ = false;
};
}  // namespace ppg
