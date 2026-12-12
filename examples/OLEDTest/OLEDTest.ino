#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22, 400000);
  Wire.setTimeOut(20);
  Wire.beginTransmission(0x3c);
  if (Wire.endTransmission() != 0 || !oled.begin(SSD1306_SWITCHCAPVCC, 0x3c, false, false)) {
    Serial.println("OLED 0x3C baslatilamadi.");
    return;
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(8, 20);
  oled.print("OLED calisiyor");
  oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.display();
}
void loop() {}
