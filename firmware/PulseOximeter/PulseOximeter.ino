#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "src/measurement.hpp"
#include "src/sensor.hpp"

constexpr int sdaPin = 21, sclPin = 22;
constexpr uint8_t oledAddress = 0x3c, ledLevel = 60;
Adafruit_SSD1306 oled(128, 64, &Wire, -1, 400000UL, 400000UL);
Sensor sensor;
Measurement measurement;
ppg::Baseline redBaseline, irBaseline;
ppg::Butterworth redFilter, irFilter;
ppg::Pair lastSample{};
bool sensorReady = false, oledReady = false, calculated = false;
bool recovering = false;
char outputMode = 'm';
uint32_t lastPoll = 0, lastSampleAt = 0, lastDisplay = 0, lastReport = 0;
uint32_t lastRetry = 0, reportPairs = 0, pairs = 0;
uint32_t losses = 0, busErrors = 0, timeouts = 0, serialDrops = 0;
char row[240];

void emitRow() {
  const size_t length = strlen(row);
  if (Serial.availableForWrite() >= int(length)) Serial.write(row, length);
  else ++serialDrops;
}

void resetMeasurement() {
  measurement.reset();
  lastSample = {};
  redBaseline = {};
  irBaseline = {};
  redFilter = {};
  irFilter = {};
  calculated = false;
}

void resetFifo() {
  resetMeasurement();
  recovering = true;
  sensorReady = sensorReady && sensor.clear();
  lastPoll = lastSampleAt = lastRetry = millis();
}

void ingest(uint32_t red, uint32_t ir) {
  lastSample = {red, ir};
  lastSampleAt = millis();
  ++pairs;
  recovering = false;
  calculated = measurement.ingest(lastSample) || calculated;
  // Track the baseline for all modes so entering a plot needs no DC warmup.
  const float redAc = redBaseline.push(red);
  const float irAc = irBaseline.push(ir);
  if (outputMode == 'r')
    snprintf(row, sizeof row, "RED:%lu\tIR:%lu\n", (unsigned long)red, (unsigned long)ir);
  else if (outputMode == 'p')
    snprintf(row, sizeof row, "RED_AC:%.1f\tIR_AC:%.1f\n", redAc, irAc);
  else if (outputMode == 'f')
    snprintf(row, sizeof row, "RED_BP:%.1f\tIR_BP:%.1f\n", redFilter.push(redAc), irFilter.push(irAc));
  else if (outputMode == 'c')
    snprintf(row, sizeof row, "%lu,%lu,%lu,%lu\n", (unsigned long)pairs,
        (unsigned long)lastSampleAt, (unsigned long)red, (unsigned long)ir);
  else return;
  emitRow();
}

void serialCommands() {
  for (unsigned i = 0; i < 8 && Serial.available(); ++i) {
    const char command = Serial.read();
    switch (command) {
      case 'r': case 'p': case 'd': case 'm':
        outputMode = command;
        break;
      case 'f':
        outputMode = command;
        redFilter = {};
        irFilter = {};
        break;
      case 'c':
        outputMode = command;
        Serial.println("sample_id,read_ms,red,ir");
        break;
      case 'x':
        resetFifo();
        break;
      case 'h':
        outputMode = 'm';
        Serial.println("r=raw p=ac f=filter d=diagnostics m=measurement c=csv x=reset");
        break;
    }
  }
}

void drawDisplay() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println("MAX30102 PROTOTIP");
  oled.setCursor(0, 15);
  if (!sensorReady) oled.println("Sensor/I2C hatasi");
  else if (recovering) oled.println("Yeniden olculuyor");
  else {
    const auto status = ppg::view(measurement.hasContact(), measurement.count(), measurement.result);
    if (status == ppg::View::NoFinger) oled.println("Parmak yerlestirin");
    else if (measurement.clipped) oled.println("LED/ADC doygunlugu");
    else if (status == ppg::View::Filling) {
      oled.println("Olcum yapiliyor");
      oled.drawRect(0, 40, 102, 8, SSD1306_WHITE);
      if (measurement.count()) oled.fillRect(1, 41, measurement.count(), 6, SSD1306_WHITE);
    } else {
      oled.setTextSize(2);
      oled.print("BPM ");
      if (measurement.result.bpmValid) oled.println(measurement.result.bpm);
      else oled.println("--");
      oled.print("O2  ");
      if (measurement.result.spo2Valid) { oled.print(measurement.result.spo2); oled.println("%"); }
      else oled.println("--");
      oled.setTextSize(1);
      if (status == ppg::View::Weak) oled.print("Sinyali kontrol et");
      if (status == ppg::View::Partial) oled.print("Kismi sonuc");
    }
  }
  oled.display();
}

void report(uint32_t now) {
  const uint32_t elapsed = now - lastReport;
  if (elapsed < 1000) return;
  if (outputMode == 'd') {
    snprintf(row, sizeof row,
        "hz=%.1f n=%lu red=%lu ir=%lu win=%u validHR=%d validO2=%d clip=%d fifo=%lu i2c=%lu timeout=%lu serial=%lu oled=%d\n",
        (pairs - reportPairs) * 1000.0 / elapsed, (unsigned long)pairs,
        (unsigned long)lastSample.red, (unsigned long)lastSample.ir, (unsigned)measurement.count(),
        measurement.algorithmBpmValid, measurement.algorithmSpo2Valid, int(measurement.clipped),
        (unsigned long)losses, (unsigned long)busErrors, (unsigned long)timeouts,
        (unsigned long)serialDrops, int(oledReady));
    emitRow();
  } else if (outputMode == 'm') {
    const auto& result = measurement.result;
    if (calculated || !result.bpmValid || !result.spo2Valid) {
      char bpm[12] = "--", spo2[12] = "--";
      if (result.bpmValid) snprintf(bpm, sizeof bpm, "%ld", (long)result.bpm);
      if (result.spo2Valid) snprintf(spo2, sizeof spo2, "%ld%%", (long)result.spo2);
      snprintf(row, sizeof row, "BPM=%s SpO2=%s validHR=%d validO2=%d pencere=%u sensor=%d oled=%d\n",
          bpm, spo2, measurement.algorithmBpmValid, measurement.algorithmSpo2Valid,
          unsigned(measurement.count()), int(sensorReady), int(oledReady));
      emitRow();
    }
  }
  calculated = false;
  lastReport = now;
  reportPairs = pairs;
}

bool probeOled() {
  Wire.beginTransmission(oledAddress);
  return Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, oledAddress, false, false);
}

void setup() {
  Serial.setTxBufferSize(512);
  Serial.begin(115200);
  Wire.begin(sdaPin, sclPin, 400000);
  Wire.setTimeOut(20);
  oled.setTextColor(SSD1306_WHITE);
  oledReady = probeOled();
  sensorReady = sensor.begin(ledLevel);
  lastRetry = lastSampleAt = lastPoll = millis();
}

void loop() {
  serialCommands();
  uint32_t now = millis();
  if (!sensorReady && now - lastRetry >= 2000) {
    sensorReady = sensor.begin(ledLevel);
    lastRetry = lastPoll = lastSampleAt = millis();
    now = lastPoll;
  }
  if (sensorReady && now - lastPoll >= 5) {
    const uint32_t gap = now - lastPoll;
    lastPoll = now;
    const auto status = sensor.poll(gap, [](ppg::Pair sample) { ingest(sample.red, sample.ir); });
    if (status == Sensor::Status::Overflow) {
      ++losses;
      resetFifo();
    } else if (status == Sensor::Status::BusError) {
      ++busErrors;
      resetFifo();
    } else if (millis() - lastSampleAt >= 300) {
      ++timeouts;
      resetMeasurement();
      recovering = true;
      sensorReady = false;
      lastRetry = millis();
    }
  }
  now = millis();
  report(now);
  if (oledReady && now - lastDisplay >= 250) {
    lastDisplay = now;
    drawDisplay();
  }
}
