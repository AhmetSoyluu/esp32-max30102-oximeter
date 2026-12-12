# ESP32 ve MAX30102 ile canlı nabız grafiği ve SpO₂ tahmini

ESP32 WROOM, MAX30102'den saniyede 100 RED/IR çifti okur. OLED'de filtrelenmiş nabız dalgası, atım simgesi, BPM ve tahmini SpO₂ görünür. Arduino için gereken proje kodu tek bir dosyadadır.

**[Projeyi ZIP olarak indir](https://github.com/AhmetSoyluu/esp32-max30102-oximeter/archive/refs/heads/main.zip) · [Adım adım Türkçe kurulum](docs/kurulum.md) · [Tek dosyalı Arduino kodu](firmware/PulseOximeter/PulseOximeter.ino)**

> Eğitim amaçlı prototip. SpO₂ hesabı deneysel katsayılar kullanır. Fiziksel donanım testleri ve referans karşılaştırması bekleniyor. Sağlık kararlarında kullanmayın. [FDA oksimetre kılavuzu](https://www.fda.gov/consumers/consumer-updates/pulse-oximeters-and-oxygen-concentrators-what-know-about-home-oxygen-therapy)

![ESP32, MAX30102 ve SSD1306 bağlantı şeması](docs/baglanti.svg)

## Hızlı başlangıç

1. ZIP'i çıkart. ESP32'nin USB bağlantısını kesip 3,3 V uyumlu modülleri şemaya göre bağla. İki kart da GPIO 21 (SDA), GPIO 22 (SCL) ve GND hatlarını paylaşır.
2. [Arduino IDE 2'yi indir](https://www.arduino.cc/en/software). **esp32 by Espressif Systems 2.0.17** kart paketini ve [dört kütüphaneyi](docs/kurulum.md#3-kart-paketini-ve-kütüphaneleri-kur) kur.
3. USB veri kablosunu bağla. **ESP32 Dev Module** ve kartın COM portunu seç.
4. **Dosya → Aç** ile `firmware/PulseOximeter/PulseOximeter.ino` dosyasını aç. **Doğrula** ve ardından **Yükle** düğmesine bas.
5. Parmağını sensörün üzerinde hafifçe tut. İlk iki saniye filtreler oturur. BPM için dört geçerli atım aralığı, SpO₂ için üç geçerli oran tahmini gerekir. İlk denemede elini 15–20 saniye sabit tut.
6. **Seri Monitör**'ü **115200 baud** ile aç. Başlangıçtaki teşhis satırında `hz` yaklaşık 100 olmalı. **Seri Çizici**'de `w` göndererek dalga, eşik ve atım işaretlerini izle.

## Türkçe rehberler

| Konu | Rehber |
|---|---|
| Bağlantı, sürümler, örnekler ve ilk yükleme | [Kurulum](docs/kurulum.md) |
| 100 Hz, filtreler, BPM, SpO₂ ve seri komutlar | [PPG işleme](docs/ppg.md) |
| Sinyal sorunları ve referans ölçüm tablosu | [Donanım testleri](docs/test.md) |
| Otomatik testler, geliştirme ve yayın | [GitHub kullanımı](docs/github.md) |

## Kaynaklar

[MIT lisansı](LICENSE) · [MAX30102 veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf) · [SparkFun MAX3010x sürücüsü](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library) · [Analog Devices ölçüm profilleri](https://www.analog.com/media/en/technical-documentation/user-guides/max3010x-ev-kits-recommended-configurations-and-operating-profiles.pdf)
