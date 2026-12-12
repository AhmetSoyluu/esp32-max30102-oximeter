# İlk kurulum ve ilk ölçüm

## 1. Projeyi ve Arduino IDE'yi indir

1. [GitHub proje sayfasını](https://github.com/AhmetSoyluu/esp32-max30102-oximeter) aç. Yeşil **Code** düğmesinden **Download ZIP** seçeneğini kullan.
2. Windows'ta ZIP dosyasına sağ tıkla, **Tümünü ayıkla** seçeneğine bas. Açılan proje klasöründe `firmware`, `examples` ve `docs` klasörlerini görmelisin.
3. [Arduino IDE 2'yi indir](https://www.arduino.cc/en/software), yükle ve aç.

ESP32 WROOM geliştirme kartını, MAX30102 modülünü, 128×64 SSD1306 I²C ekranını, jumper kablolarını ve veri aktarabilen bir USB kablosunu hazırla.

## 2. Kartları bağla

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

## 3. Kart paketini ve kütüphaneleri kur

1. Arduino IDE 2'yi aç. **Dosya → Tercihler → Ek Kart Yöneticisi URL'leri** alanına https://espressif.github.io/arduino-esp32/package_esp32_index.json adresini ekle.
2. **Kart Yöneticisi** bölümünde **esp32 by Espressif Systems** paketinin **2.0.17** sürümünü kur. [Espressif kurulum kılavuzu](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
3. **Kütüphane Yöneticisi** bölümünde aşağıdaki paketleri adlarıyla bul ve belirtilen sürümü seç.

| Paket | Sürüm |
|---|---|
| SparkFun MAX3010x Pulse and Proximity Sensor Library | 1.1.2 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit GFX Library | 1.12.1 |
| Adafruit BusIO | 1.17.1 |

## 4. USB, kart ve portu seç

1. ESP32'yi USB veri kablosuyla bilgisayara bağla.
2. **Araçlar → Kart → esp32 → ESP32 Dev Module** öğesini seç.
3. **Araçlar → Port** listesinden kartın COM portunu seç. Emin değilsen USB'yi çıkarıp taktığında eklenen porta bak.

## 5. Bağlantıyı kontrol et ve ana kodu yükle

1. Arduino IDE'de **Dosya → Aç** ile çıkardığın klasörden `examples/I2CScanner/I2CScanner.ino` dosyasını aç ve **Yükle** düğmesine bas. **Araçlar → Seri Monitör** üzerinden **115200 baud** seç. Listede OLED için **0x3C**, MAX30102 için **0x57** görünmeli.
2. Ekranı ayrı denemek için `examples/OLEDTest/OLEDTest.ino` dosyasını aç ve yükle. OLED'de çerçeve ve **OLED calisiyor** yazısı görünmeli.
3. `firmware/PulseOximeter/PulseOximeter.ino` dosyasını aç. Bu sürüm tek dosyalıdır. Önceki sürümden geçiyorsan yeni ZIP'i ayrı bir klasöre çıkararak eski kaynak dosyalarının derlemeye karışmasını önle. **Doğrula** düğmesi derler. Ardından **Yükle** düğmesi yazılımı ESP32'ye aktarır.

## 6. İlk ölçümü al

1. Ekranda **Parmagini sensore** yazısı göründüğünde parmak ucunu sensörün üzerine hafifçe koy. Elini masaya dayayıp 15–20 saniye sabit tut.
2. **Sinyal oturuyor...** ilk iki saniyede görünür. Ardından **Nabiz araniyor...** sırasında grafiği izle. Dört geçerli atım aralığı toplandığında BPM görünür. Kalp simgesi algılanan atımları gösterir.
3. **SpO2 hesaplaniyor...** yazısı sırasında geçerli tahminlerin birikmesini bekle. **--** görülen satırda henüz geçerli sonuç yoktur. Sonuçlar hazır olduğunda alt satırda yaklaşık PI görünür.
4. Seri Monitör'ü **115200 baud** ile aç. Teşhis satırında `hz` yaklaşık 100, parmak yerleştirilince `finger=1` olmalı. `validHR` ve `validO2` alanları hesaplama durumunu gösterir.
5. Canlı grafiği bilgisayarda izlemek için **Araçlar → Seri Çizici** ekranında `w` gönder. [Diğer seri komutlar ve grafik açıklamaları](ppg.md)

## Kurulum hataları

| Belirti | Kontrol |
|---|---|
| COM portu yok | Başka bir USB veri kablosu ve USB girişi dene. Kartın USB–seri dönüştürücüsünü kontrol et. |
| Yükleme **Connecting…** satırında kalıyor | Kartta BOOT düğmesi varsa bağlantı aranırken basılı tut, yazma başladığında bırak. Portu kullanan diğer Seri Monitör pencerelerini kapat. |
| **No such file or directory** hatası | Hata mesajındaki eksik kütüphaneyi kontrol et. Örneğin `MAX30105.h` eksikse SparkFun MAX3010x paketini kur. |
| Tarayıcıda 0x3C veya 0x57 eksik | USB'yi çıkar. Ortak GND, 3,3 V uyumu ve SDA/SCL bağlantılarını pin etiketlerinden doğrula. |
| OLED'de **Hareket! Sabit tut** veya uzun süre **Nabiz araniyor...** | Parmağını sabit tut, sensörü doğrudan ışıktan koru ve [donanım testlerini](test.md) uygula. |
