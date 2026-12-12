# Bağlantı ve Arduino IDE kurulumu

## 1. Kartları bağla

USB kablosu çıkarılmışken kabloları bağla. Şema pin adlarını gösterir. Kart üzerindeki fiziksel pin dizilimini etiketlerden kontrol et.

| ESP32 WROOM geliştirme kartı | MAX30102 modülü | SSD1306 I²C modülü |
|---|---|---|
| GPIO 21 | SDA | SDA |
| GPIO 22 | SCL | SCL |
| GND | GND | GND |
| 3V3 | VIN veya VCC | VCC |
| I²C adresi | 0x57 | 0x3C |

![Ortak I²C bağlantısı](baglanti.svg)

Şema, 3,3 V besleme girişine uygun hazır modüller ve 128×64 SSD1306 içindir. MAX30102 entegresinin kendi beslemeleri farklıdır. Modülün veri sayfasından VIN/VCC etiketini, 3,3 V uyumluluğunu ve SDA/SCL hatlarının 3,3 V'a çekildiğini doğrula. [MAX30102 veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf)

## 2. Kütüphaneleri kur

1. Arduino IDE 2'yi aç. **Dosya → Tercihler → Ek Kart Yöneticisi URL'leri** alanına https://espressif.github.io/arduino-esp32/package_esp32_index.json adresini ekle.
2. **Kart Yöneticisi** bölümünde **esp32 by Espressif Systems** paketinin **2.0.17** sürümünü kur. [Espressif kurulum kılavuzu](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
3. **Kütüphane Yöneticisi** bölümünde aşağıdaki paketleri adlarıyla bul ve belirtilen sürümü seç.

| Paket | Sürüm |
|---|---|
| SparkFun MAX3010x Pulse and Proximity Sensor Library | 1.1.2 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit GFX Library | 1.12.1 |
| Adafruit BusIO | 1.17.1 |

## 3. USB, kart ve portu seç

1. ESP32'yi USB veri kablosuyla bilgisayara bağla.
2. **Araçlar → Kart → esp32 → ESP32 Dev Module** öğesini seç.
3. **Araçlar → Port** listesinden kartın COM portunu seç. Emin değilsen USB'yi çıkarıp taktığında eklenen porta bak.
4. [I2CScanner](../examples/I2CScanner/I2CScanner.ino) dosyasını aç ve **Yükle** düğmesine bas. Seri Monitör'ü 115200 baud'a ayarla. Hem **0x3C** hem **0x57** görünmeli.
5. [OLEDTest](../examples/OLEDTest/OLEDTest.ino) ile ekranda çerçeveyi ve **OLED calisiyor** yazısını doğrula.
6. [PulseOximeter.ino](../firmware/PulseOximeter/PulseOximeter.ino) dosyasını aç. **Doğrula** düğmesi derlemeyi, **Yükle** düğmesi karta aktarımı başlatır.

Yükleme **Connecting…** satırında kalırsa kartta BOOT düğmesi varsa düğmeyi basılı tut, yazma başladığında bırak. COM portu görünmüyorsa başka bir veri kablosu dene ve kartın kullandığı USB–seri dönüştürücüyü kontrol et. Seri Monitör'ü kullanan başka uygulamalar açıksa kapat.
