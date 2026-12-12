// ESP32 WROOM + MAX30102 + SSD1306. Tek dosyalı eğitim prototipi.
// SDA 21, SCL 22, ortak GND, 3,3 V uyumlu modüller.
// 100 Hz -> DC takibi -> Butterworth -> tepe aralıkları ve RMS oranı.
#include <stdint.h>
#include <math.h>
#ifdef ARDUINO
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MAX30105.h>
#endif

#ifndef PLOT_SERIAL
#define PLOT_SERIAL 0  // 1 ile açılışta doğrudan Serial Plotter
#endif
constexpr uint16_t PPG_FS = 100;
constexpr float PPG_HP_FC = 0.5f, PPG_LP_FC = 4.0f;
constexpr uint32_t PPG_FINGER_ON = 15000, PPG_FINGER_OFF = 10000;
constexpr uint32_t PPG_SATURATION = 260000;
constexpr uint16_t PPG_SETTLE_SAMPLES = 2 * PPG_FS;
constexpr uint16_t PPG_MIN_INTERVAL = 30, PPG_MAX_INTERVAL = 150;
constexpr float PPG_MIN_PEAK = 12.0f, PPG_ARTIFACT_FRAC = 0.03f;
constexpr float PPG_MIN_PI = 0.10f;
// Deneysel katsayılar. Bu sensör ve optik düzenek için kalibrasyon bekliyor.
constexpr float PPG_SPO2_A = 110.0f, PPG_SPO2_B = 25.0f;
constexpr uint16_t PPG_SPO2_WIN = 4 * PPG_FS, PPG_SPO2_MINWIN = 3 * PPG_FS;
constexpr uint8_t PPG_HIST = 8;
constexpr uint8_t LED_CURRENT_RED = 0x3C, LED_CURRENT_IR = 0x3C;
constexpr int SDA_PIN = 21, SCL_PIN = 22;
constexpr uint32_t I2C_CLOCK = 400000, DISPLAY_PERIOD_MS = 60;
constexpr uint8_t OLED_ADDRESS = 0x3C, MAX_ADDR = 0x57;

struct Biquad {
  float b0, b1, b2, a1, a2;
  float z1 = 0, z2 = 0;

  Biquad(float cutoff, float q, bool highPass) {
    const float w = 6.28318530718f * cutoff / PPG_FS;
    const float c = cosf(w), alpha = sinf(w) / (2 * q);
    const float a0 = 1 + alpha;
    b0 = (highPass ? 1 + c : 1 - c) / (2 * a0);
    b1 = (highPass ? -2 : 2) * b0;
    b2 = b0;
    a1 = -2 * c / a0;
    a2 = (1 - alpha) / a0;
  }

  float process(float x) {
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
  void reset() { z1 = z2 = 0; }
};

struct BandPass {
  Biquad hp1{PPG_HP_FC, 0.54119610f, true}, hp2{PPG_HP_FC, 1.30656296f, true};
  Biquad lp1{PPG_LP_FC, 0.54119610f, false}, lp2{PPG_LP_FC, 1.30656296f, false};
  float process(float x) {
    return lp2.process(lp1.process(hp2.process(hp1.process(x))));
  }
  void reset() {
    hp1.reset();
    hp2.reset();
    lp1.reset();
    lp2.reset();
  }
};

// Dolu bölüm ilk yazımdan itibaren [0, count) aralığındadır.
// Tampon dolduğunda RMS ve medyan için örneklerin sırası önemsizdir.
template<unsigned Capacity>
struct History {
  float values[Capacity]{};
  unsigned pos = 0, count = 0;

  void clear() { pos = count = 0; }
  void push(float value) {
    values[pos] = value;
    pos = (pos + 1) % Capacity;
    if (count < Capacity) ++count;
  }
  float rms() const {
    double sum = 0;
    for (unsigned i = 0; i < count; ++i) sum += double(values[i]) * values[i];
    return count ? sqrtf(float(sum / count)) : 0;
  }
  float statistic(bool trimmedMean = false) const {
    if (!count) return 0;
    float sorted[Capacity];
    for (unsigned i = 0; i < count; ++i) {
      unsigned j = i;
      while (j && sorted[j - 1] > values[i]) {
        sorted[j] = sorted[j - 1];
        --j;
      }
      sorted[j] = values[i];
    }
    if (!trimmedMean) return (sorted[(count - 1) / 2] + sorted[count / 2]) * 0.5f;
    const unsigned trim = count >= 5 ? 1 : 0;
    float sum = 0;
    for (unsigned i = trim; i < count - trim; ++i) sum += sorted[i];
    return sum / (count - 2 * trim);
  }
};

class PPGProcessor {
 public:
  bool fingerPresent = false, settling = false, artifact = false, saturated = false;
  bool beat = false, bpmValid = false, spo2Valid = false;
  float wave = 0, threshold = 0, bpm = 0, spo2 = 0;
  float perfusionIdx = 0, lastR = 0, dcIR = 0, dcRed = 0;
  float env = 0, filteredRed = 0;
  unsigned getHist() const { return intervals.count; }
  unsigned getFill() const { return irWindow.count; }
  uint32_t getSinceBeat() const { return n - lastPeakN; }

  void reset() {
    fingerPresent = settling = artifact = saturated = false;
    wave = filteredRed = dcIR = dcRed = 0;
    n = hold = 0;
    bpIR.reset();
    bpRed.reset();
    clearSignal();
  }

  void update(uint32_t ir, uint32_t red) {
    beat = false;
    if (ir >= PPG_SATURATION || red >= PPG_SATURATION) {
      reset();
      saturated = true;
      return;
    }
    saturated = false;
    if (fingerPresent && ir < PPG_FINGER_OFF) reset();
    if (!fingerPresent) {
      if (ir <= PPG_FINGER_ON) return;
      fingerPresent = true;
      dcIR = ir;
      dcRed = red;
    }
    ++n;
    const float alpha = n < PPG_FS ? 1.0f / (n + 1) : 0.01f;
    dcIR += alpha * (ir - dcIR);
    dcRed += alpha * (red - dcRed);
    const float acIR = bpIR.process(ir - dcIR);
    filteredRed = bpRed.process(red - dcRed);
    wave = -acIR;
    settling = n <= PPG_SETTLE_SAMPLES;
    if (settling) {
      prevY = wave;
      return;
    }

    if (fabsf(acIR) > PPG_ARTIFACT_FRAC * dcIR) {
      hold = PPG_FS;
      clearSignal();
    }
    artifact = hold > 0;
    if (artifact) {
      --hold;
      prevY = wave;
      return;
    }

    irWindow.push(acIR);
    redWindow.push(filteredRed);
    env = fmaxf(0.998f * env, wave);
    threshold = fmaxf(PPG_MIN_PEAK, 0.5f * env);
    if (!above) {
      if (wave > threshold && wave >= prevY) {
        above = true;
        candidate = wave;
        candidateN = n;
      }
    } else if (wave > candidate) {
      candidate = wave;
      candidateN = n;
    } else if (wave < threshold) {
      above = false;
      confirmPeak(candidateN, candidate);
    }
    prevY = wave;
    if (hasLast && n - lastPeakN > 250) {
      clearSignal();
      return;
    }
    bpmValid = intervals.count >= 4;
    if (!bpmValid) clearEstimate();
    if (n % PPG_FS == 0 && bpmValid) computeSpo2();
  }

 private:
  BandPass bpIR, bpRed;
  uint32_t n = 0, hold = 0, candidateN = 0, lastPeakN = 0;
  float prevY = 0, candidate = 0, lastPeakV = 0;
  bool above = false, hasLast = false;
  uint8_t rejects = 0;
  History<PPG_HIST> intervals;
  History<PPG_SPO2_WIN> irWindow, redWindow;
  History<5> estimates;

  void clearEstimate() {
    estimates.clear();
    spo2Valid = false;
    spo2 = 0;
  }
  void clearSignal() {
    above = hasLast = beat = bpmValid = false;
    env = threshold = prevY = candidate = lastPeakV = bpm = 0;
    candidateN = lastPeakN = rejects = 0;
    intervals.clear();
    irWindow.clear();
    redWindow.clear();
    perfusionIdx = lastR = 0;
    clearEstimate();
  }

  void confirmPeak(uint32_t pn, float pv) {
    if (hasLast) {
      const uint32_t interval = pn - lastPeakN;
      if (interval < PPG_MIN_INTERVAL) return;
      if (interval > PPG_MAX_INTERVAL) {
        clearSignal();
      } else {
        if (intervals.count >= 3) {
          const float median = intervals.statistic();
          const bool small = interval < 0.65f * median && pv < 0.6f * lastPeakV;
          const bool missed = interval > 1.45f * median;
          if (small || missed) {
            if (++rejects >= 3) clearSignal();
            if (missed || !hasLast) {
              hasLast = true;
              lastPeakN = pn;
              lastPeakV = pv;
            }
            return;
          }
        }
        intervals.push(float(interval));
      }
    }
    rejects = 0;
    lastPeakN = pn;
    lastPeakV = pv;
    hasLast = beat = true;
    if (intervals.count >= 4) bpm = 60.0f * PPG_FS / intervals.statistic(true);
  }

  void computeSpo2() {
    perfusionIdx = lastR = 0;
    if (irWindow.count < PPG_SPO2_MINWIN || dcIR < 1 || dcRed < 1) {
      clearEstimate();
      return;
    }
    const float relativeIR = irWindow.rms() / dcIR;
    perfusionIdx = 100.0f * 2.828f * relativeIR;
    if (perfusionIdx < PPG_MIN_PI) {
      clearEstimate();
      return;
    }
    lastR = (redWindow.rms() / dcRed) / relativeIR;
    if (!isfinite(lastR) || lastR < 0.2f || lastR > 1.6f) {
      clearEstimate();
      return;
    }
    const float estimate = PPG_SPO2_A - PPG_SPO2_B * lastR;
    if (estimate < 70) {
      clearEstimate();
      return;
    }
    estimates.push(fminf(100, estimate));
    spo2Valid = estimates.count >= 3;
    if (spo2Valid) spo2 = estimates.statistic();
  }
};

struct FifoPair {
  uint32_t red, ir;
  static uint32_t channel(const uint8_t* bytes) {
    return (uint32_t(bytes[0] & 3) << 16) | (uint32_t(bytes[1]) << 8) | bytes[2];
  }
  static FifoPair decode(const uint8_t* bytes) {
    return {channel(bytes), channel(bytes + 3)};
  }
  // 32 örneklik FIFO'da tam tur ile boş durumu aynı işaretçileri verir.
  static int pending(const uint8_t* pointers, uint32_t gapMs) {
    if ((pointers[1] & 31) || gapMs >= 300) return -1;
    return (pointers[0] + 32 - pointers[2]) & 31;
  }
};

#ifdef ARDUINO
Adafruit_SSD1306 display(128, 64, &Wire, -1, I2C_CLOCK, I2C_CLOCK);
MAX30105 sensor;
PPGProcessor ppg;
constexpr unsigned GRAPH_W = 128;
float graph[GRAPH_W]{};
unsigned graphIdx = 0, decim = 0;
uint32_t lastBeatMs = 0, lastPollMs = 0, lastDispMs = 0, lastLogMs = 0;
uint32_t lastSampleMs = 0, lastRetryMs = 0, lastIR = 0, lastRED = 0;
uint32_t overflowCount = 0, busErrors = 0, timeouts = 0, drops = 0;
uint32_t pairs = 0, loggedPairs = 0;
bool sensorReady = false, oledReady = false, graphActive = false, haveBeat = false;
char mode = PLOT_SERIAL ? 'w' : 'd';

void clearGraph() {
  if (graphActive) memset(graph, 0, sizeof(graph));
  graphActive = haveBeat = false;
  graphIdx = decim = 0;
}

void clearMeasurement() {
  ppg.reset();
  clearGraph();
  lastIR = lastRED = 0;
}

void writeLine(const char* line) {
  const size_t length = strlen(line);
  if (Serial.availableForWrite() >= int(length)) Serial.write(line, length);
  else ++drops;
}

void processSample(uint32_t ir, uint32_t red) {
  lastIR = ir;
  lastRED = red;
  ++pairs;
  lastSampleMs = millis();
  ppg.update(ir, red);
  if (!ppg.fingerPresent || ppg.artifact) {
    clearGraph();
  } else {
    graphActive = true;
    if (++decim == 3) {
      graph[graphIdx] = ppg.wave;
      graphIdx = (graphIdx + 1) % GRAPH_W;
      decim = 0;
    }
    if (ppg.beat) {
      haveBeat = true;
      lastBeatMs = millis();
    }
  }

  char row[112];
  switch (mode) {
    case 'w':
      snprintf(row, sizeof row, "wave:%.1f\tthr:%.1f\tbeat:%.1f\n", ppg.wave,
               ppg.threshold, ppg.beat ? 2 * ppg.threshold : 0.0f);
      break;
    case 'r':
      snprintf(row, sizeof row, "RED:%lu\tIR:%lu\n", (unsigned long)red, (unsigned long)ir);
      break;
    case 'p':
      snprintf(row, sizeof row, "RED_AC:%.1f\tIR_AC:%.1f\n",
               ppg.fingerPresent ? red - ppg.dcRed : 0, ppg.fingerPresent ? ir - ppg.dcIR : 0);
      break;
    case 'f':
      snprintf(row, sizeof row, "RED_BP:%.1f\tIR_BP:%.1f\n", ppg.filteredRed, -ppg.wave);
      break;
    case 'c':
      snprintf(row, sizeof row, "%lu,%lu,%lu,%lu\n", (unsigned long)pairs,
               (unsigned long)lastSampleMs, (unsigned long)red, (unsigned long)ir);
      break;
    default: return;
  }
  writeLine(row);
}

bool readRegisters(uint8_t reg, uint8_t* bytes, size_t length) {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MAX_ADDR, length, true) != length) return false;
  return Wire.readBytes(bytes, length) == length;
}

bool beginSensor() {
  clearMeasurement();
  if (!sensor.begin(Wire, I2C_CLOCK, MAX_ADDR)) return false;
  sensor.setup(LED_CURRENT_RED, 1, 2, PPG_FS, 411, 4096);
  sensor.setPulseAmplitudeRed(LED_CURRENT_RED);
  sensor.setPulseAmplitudeIR(LED_CURRENT_IR);
  sensor.setPulseAmplitudeGreen(0);
  sensor.disableFIFORollover();
  sensor.clearFIFO();
  uint8_t config[3];
  // 0x08 > ortalama 1, taşmada dur. 0x09 > RED+IR. 0x0A > 4096, 100 Hz, 411 µs.
  if (!readRegisters(0x08, config, 3) || (config[0] & 0xF0) != 0 ||
      (config[1] & 0xC7) != 3 || (config[2] & 0x7F) != 0x27) return false;
  lastSampleMs = lastPollMs = millis();
  return true;
}

bool pollFifo(uint32_t gapMs) {
  uint8_t pointers[3];
  if (!readRegisters(0x04, pointers, 3)) return false;
  int remaining = FifoPair::pending(pointers, gapMs);
  if (remaining < 0) {
    ++overflowCount;
    clearMeasurement();
    sensor.clearFIFO();
    lastSampleMs = millis();
    return true;
  }
  while (remaining > 0) {
    const int chunk = remaining > 16 ? 16 : remaining;
    uint8_t bytes[96];
    if (!readRegisters(0x07, bytes, chunk * 6)) return false;
    for (int i = 0; i < chunk; ++i) {
      const auto sample = FifoPair::decode(bytes + i * 6);
      processSample(sample.ir, sample.red);
    }
    remaining -= chunk;
  }
  return true;
}

void drawHeart(int x, int y) {
  display.fillCircle(x - 2, y, 2, SSD1306_WHITE);
  display.fillCircle(x + 2, y, 2, SSD1306_WHITE);
  display.fillTriangle(x - 4, y + 1, x + 4, y + 1, x, y + 6, SSD1306_WHITE);
}

void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 20);
  if (!sensorReady) display.print("Sensor/I2C hatasi");
  else if (ppg.saturated) display.print("Sensor doygun");
  else if (!ppg.fingerPresent) {
    display.setCursor(13, 18);
    display.print("Parmagini sensore");
    display.setCursor(30, 30);
    display.print("hafifce koy");
    display.setCursor(26, 44);
    display.print("ve sabit tut");
  } else {
    display.setCursor(0, 0);
    display.print("BPM");
    display.setCursor(76, 0);
    display.print("SpO2");
    if (haveBeat && millis() - lastBeatMs < 150) drawHeart(56, 3);

    display.setTextSize(2);
    display.setCursor(0, 9);
    if (ppg.bpmValid) display.print(int(ppg.bpm + 0.5f));
    else display.print("--");
    display.setCursor(76, 9);
    if (ppg.spo2Valid) {
      display.print(int(ppg.spo2 + 0.5f));
      display.print('%');
    } else display.print("--");

    float scale = 20;
    for (float v : graph) scale = fmaxf(scale, fabsf(v));
    int prevY = 41;
    for (unsigned x = 0; x < GRAPH_W; ++x) {
      const float v = graph[(graphIdx + x) % GRAPH_W];
      const int y = 41 - int(13 * v / scale);
      if (x) display.drawLine(x - 1, prevY, x, y, SSD1306_WHITE);
      prevY = y;
    }
    display.setTextSize(1);
    display.setCursor(0, 56);
    if (ppg.artifact) display.print("Hareket! Sabit tut");
    else if (ppg.settling) display.print("Sinyal oturuyor...");
    else if (!ppg.bpmValid) display.print("Nabiz araniyor...");
    else if (!ppg.spo2Valid) display.print("SpO2 hesaplaniyor...");
    else {
      display.print("PI ");
      display.print(ppg.perfusionIdx, 2);
      display.print('%');
    }
  }
  display.display();
}

void serialCommands() {
  for (int i = 0; i < 8 && Serial.available(); ++i) {
    const char cmd = Serial.read();
    switch (cmd) {
      case 'w': case 'r': case 'p': case 'f': case 'm': case 'd':
        mode = cmd;
        break;
      case 'c':
        mode = cmd;
        writeLine("sample_id,read_ms,red,ir\n");
        break;
      case 'x':
        clearMeasurement();
        if (sensorReady) sensor.clearFIFO();
        lastSampleMs = lastPollMs = millis();
        break;
      case 'h':
        mode = 'd';
        writeLine("d=diag m=result w=wave/threshold/beat r=raw p=ac f=filtered c=csv x=reset\n");
        break;
    }
  }
}

void report(uint32_t now) {
  const uint32_t elapsed = now - lastLogMs;
  if (elapsed < 1000) return;
  const float hz = float(pairs - loggedPairs) * 1000 / elapsed;
  lastLogMs = now;
  loggedPairs = pairs;
  if (mode != 'm' && mode != 'd') return;
  char bpm[16] = "--", oxygen[16] = "--", row[384];
  if (ppg.bpmValid) snprintf(bpm, sizeof bpm, "%.1f", ppg.bpm);
  if (ppg.spo2Valid) snprintf(oxygen, sizeof oxygen, "%.1f", ppg.spo2);
  if (mode == 'm') {
    snprintf(row, sizeof row, "BPM=%s SpO2=%s validHR=%d validO2=%d\n",
             bpm, oxygen, ppg.bpmValid, ppg.spo2Valid);
  } else {
    snprintf(row, sizeof row,
        "hz=%.1f n=%lu finger=%d IR=%lu RED=%lu dcIR=%.0f dcRED=%.0f env=%.1f thr=%.1f "
        "hist=%u since=%lu fill=%u BPM=%s validHR=%d SpO2=%s validO2=%d PI=%.2f R=%.3f "
        "art=%d sat=%d settle=%d ovf=%lu i2c=%lu timeout=%lu drops=%lu sensor=%d oled=%d\n",
        hz, (unsigned long)pairs, ppg.fingerPresent, (unsigned long)lastIR, (unsigned long)lastRED,
        ppg.dcIR, ppg.dcRed, ppg.env, ppg.threshold, ppg.getHist(),
        (unsigned long)ppg.getSinceBeat(), ppg.getFill(), bpm, ppg.bpmValid,
        oxygen, ppg.spo2Valid, ppg.perfusionIdx, ppg.lastR, ppg.artifact,
        ppg.saturated, ppg.settling, (unsigned long)overflowCount, (unsigned long)busErrors,
        (unsigned long)timeouts, (unsigned long)drops, sensorReady, oledReady);
  }
  writeLine(row);
}

void setup() {
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN, I2C_CLOCK);
  Wire.setTimeOut(20);
  Wire.beginTransmission(OLED_ADDRESS);
  oledReady = Wire.endTransmission() == 0 &&
              display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, false, false);
  if (oledReady) {
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
  }
  sensorReady = beginSensor();
  lastRetryMs = lastLogMs = millis();
}

void loop() {
  serialCommands();
  uint32_t now = millis();
  if (!sensorReady && now - lastRetryMs >= 2000) {
    sensorReady = beginSensor();
    now = lastRetryMs = millis();
  }
  if (sensorReady && now - lastPollMs >= 10) {
    const uint32_t gap = now - lastPollMs;
    lastPollMs = now;
    const bool ok = pollFifo(gap);
    if (!ok || millis() - lastSampleMs >= 300) {
      if (ok) ++timeouts;
      else ++busErrors;
      clearMeasurement();
      sensorReady = false;
      lastRetryMs = millis();
    }
  }
  now = millis();
  report(now);
  if (oledReady && now - lastDispMs >= DISPLAY_PERIOD_MS) {
    lastDispMs = now;
    updateOLED();
  }
}
#endif
