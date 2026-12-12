#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../firmware/PulseOximeter/PulseOximeter.ino"

static void feed(PPGProcessor& p, int samples, float bpm, float ratio = 0.6f) {
  for (int i = 0; i < samples; ++i) {
    const float pulse = sinf(6.28318530718f * i * bpm / (60 * PPG_FS));
    p.update(uint32_t(80000 + 800 * pulse), uint32_t(60000 + 600 * ratio * pulse));
  }
}

static void testFifo() {
  const uint8_t bytes[]{0xfe, 0x34, 0x56, 0xfc, 0x78, 0x90};
  const auto sample = FifoPair::decode(bytes);
  assert(sample.red == 0x23456 && sample.ir == 0x7890);
  const uint8_t wrapped[]{2, 0, 30}, loss[]{0, 1, 0}, empty[]{0, 0, 0};
  assert(FifoPair::pending(wrapped, 10) == 4);
  assert(FifoPair::pending(loss, 10) == -1);
  assert(FifoPair::pending(empty, 10) == 0);
  assert(FifoPair::pending(empty, 300) == -1);
}

static void testHistory() {
  History<400> window;
  for (int i = 0; i < 410; ++i) window.push(1234);
  window.clear();
  for (int i = 0; i < 300; ++i) window.push(2);
  assert(window.count == 300 && window.rms() == 2);
  for (int i = 0; i < 400; ++i) window.push(3);
  assert(window.rms() == 3);
  History<8> beats;
  for (int v : {30, 79, 80, 81, 150}) beats.push(v);
  assert(beats.statistic() == 80 && beats.statistic(true) == 80);
}

static void testSyntheticSignals() {
  for (float bpm : {50.f, 60.f, 75.f, 100.f, 120.f, 150.f}) {
    PPGProcessor p;
    feed(p, 1600, bpm);
    std::printf("Synthetic %.0f BPM -> %.1f, R=%.3f, estimate=%.1f\n",
                bpm, p.bpm, p.lastR, p.spo2);
    assert(p.bpmValid && fabsf(p.bpm - bpm) < 1.0f);
    assert(p.spo2Valid && fabsf(p.spo2 - 95) < 0.5f);
    assert(p.getFill() == 400 && p.getHist() == 8);
  }
  PPGProcessor p;
  feed(p, 1200, 75, 0);
  assert(p.bpmValid && !p.spo2Valid);
  p.reset();
  feed(p, 1200, 75, 1.8f);
  assert(p.bpmValid && !p.spo2Valid);
  p.reset();
  feed(p, 1200, 75, 1.0f);
  assert(p.spo2Valid && fabsf(p.spo2 - 85) < 0.5f);
  for (int i = 0; i < 1000; ++i) p.update(80000, 60000);
  assert(!p.bpmValid && !p.spo2Valid);
}

static void testRecovery() {
  PPGProcessor p;
  p.update(14000, 16000);
  assert(!p.fingerPresent);
  p.update(16000, 16000);
  p.update(11000, 16000);
  assert(p.fingerPresent);
  p.update(9000, 16000);
  assert(!p.fingerPresent);
  feed(p, 200, 60);
  assert(p.settling && !p.bpmValid && !p.spo2Valid && p.getFill() == 0);
  feed(p, 1000, 60);
  assert(p.spo2Valid);
  p.update(80000, 260000);
  assert(p.saturated && !p.bpmValid && !p.spo2Valid && p.getFill() == 0);
  feed(p, 1200, 60);
  assert(!p.saturated && p.spo2Valid);
  for (int i = 0; i < 50 && !p.artifact; ++i) p.update(120000, 60000);
  assert(p.artifact && !p.bpmValid && !p.spo2Valid && p.getFill() == 0);
  feed(p, 1800, 75);
  assert(p.bpmValid && p.spo2Valid);
  p.update(500, 300);
  assert(!p.fingerPresent && !p.bpmValid && !p.spo2Valid && p.getHist() == 0);
  feed(p, 1200, 75);
  p.reset();
  assert(!p.fingerPresent && !p.bpmValid && !p.spo2Valid && !p.saturated);
  assert(p.getFill() == 0 && p.getHist() == 0 && p.lastR == 0);
}

static float filterRms(float hz) {
  BandPass filter;
  double energy = 0;
  for (int i = 0; i < 2000; ++i) {
    const float y = filter.process(cosf(6.28318530718f * i * hz / PPG_FS));
    if (i >= 1000) energy += y * y;
  }
  return sqrtf(energy / 1000);
}

int main() {
  testFifo();
  testHistory();
  testSyntheticSignals();
  testRecovery();
  assert(filterRms(0) < 0.001f && filterRms(0.1f) < 0.01f);
  assert(filterRms(1.2f) > 0.65f && filterRms(9) < 0.05f);
  std::puts("PASS: FIFO, RMS, intervals, synthetic PPG, recovery, filter.");
}
