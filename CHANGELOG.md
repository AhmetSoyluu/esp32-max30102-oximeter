# Sürüm geçmişi

## v0.2.0 Prototip

- Tek dosyalı Arduino eskizi, 100 Hz RED/IR örnekleme ve 0,5–4 Hz Butterworth filtreleme.
- Uyarlamalı tepe algılama ile BPM, normalize RMS oranından deneysel SpO₂ ve PI.
- OLED'de canlı PPG grafiği ve atım simgesi. Seri Çizici için yeni `w` komutu.
- Parmak kaldırma, doygunluk, hareket ve FIFO kaybından sonra sonuçları sıfırlama.
- 50–150 BPM sentetik testleri. Gerçek donanım ve referans oksimetre karşılaştırması bekleniyor.

## v0.1.0 Prototip

- ESP32 ve MAX30102 ile 25 Hz RED/IR toplama ve kayan Maxim ölçüm penceresi.
- SSD1306 durum ekranı, seri ham veri ve PPG grafikleri, FIFO ve geçerlilik teşhisi.
- Türkçe kurulum rehberi, bağlantı şeması, otomatik testler ve donanım test formu.
- Fiziksel prototip ve referans oksimetre karşılaştırması bekleniyor.
