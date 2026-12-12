#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22, 100000);
  Wire.setTimeOut(20);
}

void loop() {
  Serial.println("I2C taramasi");
  for (uint8_t address = 8; address < 120; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) Serial.printf("0x%02X\n", address);
  }
  delay(3000);
}
