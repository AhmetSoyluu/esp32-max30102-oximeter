# ESP32 ve MAX30102 ile nabız ve SpO₂ prototipi

ESP32, MAX30102'nin kırmızı (RED) ve kızılötesi (IR) örneklerini toplar. Maxim algoritması dakikadaki nabzı (BPM) ve tahmini oksijen doygunluğunu (SpO₂) hesaplar. SSD1306 ekranında her sonuç kendi geçerlilik bayrağına göre gösterilir.

Bu proje eğitim amaçlıdır. Sağlık kararlarında kullanmayın. Fiziksel donanım doğrulaması ve referans oksimetre karşılaştırması bekleniyor. Sentetik testler algoritma entegrasyonunu kontrol eder. [Oksimetre ölçümlerinin sınırlamaları](https://www.fda.gov/consumers/consumer-updates/pulse-oximeters-and-oxygen-concentrators-what-know-about-home-oxygen-therapy)

![ESP32, MAX30102 ve SSD1306 bağlantı şeması](docs/baglanti.svg)

## Hızlı başlangıç

1. 3,3 V uyumlu MAX30102 ve SSD1306 modüllerini şemaya göre bağla.
2. Arduino IDE'de **esp32 by Espressif Systems 2.0.17** kart paketini ve [kurulum rehberindeki kütüphaneleri](docs/kurulum.md#2-kütüphaneleri-kur) yükle.
3. **ESP32 Dev Module** kartını ve ESP32'nin seri portunu seç.
4. İki I²C adresini kontrol etmek için [I2CScanner](examples/I2CScanner/I2CScanner.ino) örneğini yükle. Seri Monitör'de 115200 baud ile **0x57** ve **0x3C** bekle.
5. [PulseOximeter.ino](firmware/PulseOximeter/PulseOximeter.ino) dosyasını aç ve **Yükle** düğmesine bas. Parmağını sabit tut. OLED'in ilk pencere için yaklaşık dört saniye veri toplamasını bekle.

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
