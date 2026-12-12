#include <cassert>
#include <cmath>
#include <cstdio>
#include "measurement.hpp"

static void testFifo() {
  const uint8_t frame[]{0x02, 0x34, 0x56, 0xfc, 0x78, 0x90};
  const auto sample = ppg::decodePair(frame);
  assert(sample.red == 0x23456 && sample.ir == 0x7890);
  assert(ppg::pending(2, 30) == 4 && ppg::pending(12, 12) == 0);
  assert(ppg::fifoUnsafe(1000, 0) && ppg::fifoUnsafe(5, 1));
  assert(!ppg::fifoUnsafe(5, 0));
}

static void testWindow() {
  ppg::Window window;
  for (uint32_t i = 0; i < 150; ++i) {
    assert(window.push({i, 200 + i}) == (i == 99 || i == 124 || i == 149));
  }
  uint32_t red[ppg::windowSize]{}, ir[ppg::windowSize]{};
  window.copy(red, ir);
  for (uint32_t i = 0; i < 100; ++i) {
    assert(red[i] == 50 + i && ir[i] == 250 + i);
  }
  window.reset();
  assert(window.count() == 0 && !window.push({1, 2}));
}

static void testMeasurement() {
  for (int period : {25, 20, 15}) {
    Measurement m;
    unsigned calculations = 0;
    for (int i = 0; i < 130; ++i) {
      const auto wave = std::sin(2 * 3.14159265359 * i / period);
      if (m.ingest({uint32_t(52000 + 1300 * wave), uint32_t(68000 + 2400 * wave)}))
        ++calculations;
    }
    assert(calculations == 2);
    assert(m.result.bpmValid && std::abs(m.result.bpm - 1500 / period) <= 4);
    assert(m.result.spo2Valid && m.result.spo2 <= 100);
    m.ingest({100, 100});
    assert(!m.hasContact() && !m.result.bpmValid && !m.result.spo2Valid && m.count() == 0);
    for (int i = 0; i < 105; ++i) m.ingest({52000, 68000});
    assert(!m.result.bpmValid && !m.result.spo2Valid);
    m.ingest({262143, 262143});
    assert(m.clipped && m.count() == 0);
    m.reset();
    assert(!m.hasContact() && !m.clipped && m.count() == 0);
  }
}

static void testValidity() {
  for (unsigned bits = 0; bits < 4; ++bits) {
    ppg::Result result;
    result.bpmValid = bits & 1;
    result.spo2Valid = bits & 2;
    const auto expected = bits == 0 ? ppg::View::Weak :
                          bits == 3 ? ppg::View::Valid : ppg::View::Partial;
    assert(ppg::view(true, 100, result) == expected);
    assert(ppg::view(false, 100, result) == ppg::View::NoFinger);
    assert(ppg::view(true, 99, result) == ppg::View::Filling);
  }
}

static double filterRms(double frequency) {
  ppg::Butterworth filter;
  double power = 0;
  for (int i = 0; i < 500; ++i) {
    const float value = filter.push(float(std::cos(2 * 3.14159265359 * i * frequency / 25)));
    if (i >= 250) power += value * value;
  }
  return std::sqrt(power / 250);
}

int main() {
  int32_t plateau[]{0, 2, 7, 7, 7};
  int32_t positions[15]{}, count = 0;
  maxim::maxim_peaks_above_min_height(positions, &count, plateau, 5, 1);
  assert(count == 0);
  testFifo();
  testWindow();
  testMeasurement();
  testValidity();
  assert(filterRms(0) < 0.001);
  assert(filterRms(0.1) < 0.15);
  assert(filterRms(1.2) > 0.6);
  assert(filterRms(9) < 0.2);
  std::puts("PASS: FIFO decode, window, Maxim PPG, invalidation, status and filter.");
}
