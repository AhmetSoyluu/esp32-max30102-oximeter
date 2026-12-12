# ESP32 ve MAX30102 ile nabız ve SpO₂ prototipi

ESP32, MAX30102'nin kırmızı (RED) ve kızılötesi (IR) örneklerini toplar. Maxim algoritması dakikadaki nabzı (BPM) ve tahmini oksijen doygunluğunu (SpO₂) hesaplar. SSD1306 ekranında her sonuç kendi geçerlilik bayrağına göre gösterilir.

Bu proje eğitim amaçlıdır. Sağlık kararlarında kullanmayın. Fiziksel donanım doğrulaması ve referans oksimetre karşılaştırması bekleniyor. Sentetik testler algoritma entegrasyonunu kontrol eder. [Oksimetre ölçümlerinin sınırlamaları](https://www.fda.gov/consumers/consumer-updates/pulse-oximeters-and-oxygen-concentrators-what-know-about-home-oxygen-therapy)

![ESP32, MAX30102 ve SSD1306 bağlantı şeması](docs/baglanti.svg)

## Hızlı başlangıç

1. GitHub sayfasında **Code → Download ZIP** seçeneğine tıkla veya [projeyi ZIP olarak indir](https://github.com/AhmetSoyluu/esp32-max30102-oximeter/archive/refs/heads/main.zip). ZIP'i bir klasöre çıkart.
2. USB kablosu çıkarılmışken 3,3 V uyumlu MAX30102 ve SSD1306 modüllerini yukarıdaki şemaya göre bağla.
3. [Arduino IDE 2'yi yükle](https://www.arduino.cc/en/software). **esp32 by Espressif Systems 2.0.17** kart paketini ve [dört kütüphaneyi](docs/kurulum.md#3-kart-paketini-ve-kütüphaneleri-kur) kur.
4. ESP32'yi veri aktarabilen bir USB kablosuyla bağla. Arduino IDE'de **ESP32 Dev Module** kartını ve ESP32'nin COM portunu seç.
5. Arduino IDE'de **Dosya → Aç** ile çıkardığın klasördeki `firmware/PulseOximeter/PulseOximeter.ino` dosyasını aç. **Doğrula**, ardından **Yükle** düğmesine bas.
6. OLED'de **Parmak yerlestirin** yazısını gördüğünde parmağını sensörün üzerinde sabit tut. İlk pencere yaklaşık dört saniyede dolar. Seri Monitör'ü **115200 baud** ile açarak sonuçları da görebilirsin.

Bağlantıyı önce tek tek denemek veya bir kurulum hatasını çözmek için [adım adım kurulum rehberini](docs/kurulum.md) izle.

## Türkçe eğitim

| Adım | Rehber |
|---|---|
| 1 | [Bağlantılar, Arduino IDE kurulumu ve ilk yükleme](docs/kurulum.md) |
| 2 | [FIFO, 25 Hz örnekleme, PPG grafikleri ve geçerlilik](docs/ppg.md) |
| 3 | [Donanım testleri, sorun giderme ve referans karşılaştırması](docs/test.md) |
| 4 | [Geliştirme, otomatik testler ve GitHub yayını](docs/github.md) |

Seri Monitör'de **115200 baud** kullan. **d** ile teşhis, **r** ile ham RED/IR, **p** ile AC, **f** ile filtrelenmiş PPG, **c** ile CSV, **m** ile sonuç çıktısı seçilir. **x** ölçümü sıfırlar, **h** komutları listeler.

## Lisans ve kaynaklar

Bu depoda yazılan kod MIT lisanslıdır. SparkFun sürücüsü ve Adafruit kütüphaneleri Arduino kütüphane yöneticisinden kurulur. Maxim algoritmasının SparkFun 1.1.2 sürümünden uyarlanan kopyası özgün lisans bildirimini korur. [MIT lisansı](LICENSE) · [SparkFun Example8](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library/blob/master/examples/Example8_SPO2/Example8_SPO2.ino) · [Analog Devices MAX30102 veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf)
