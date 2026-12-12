# 100 Hz PPG sinyalini inceleme

[PulseOximeter.ino](../firmware/PulseOximeter/PulseOximeter.ino) içindeki ayarlar, sinyal işleme, sensör okuma ve OLED çizimi tek eskizde yer alır. SparkFun kütüphanesi sensörü yapılandırır. ESP32, FIFO verisini doğrudan okur ve örnekleri `PPGProcessor` ile işler.

## Sensörden örnek alma

| Ayar | Değer |
|---|---|
| RED ve IR örnekleme hızı | 100 çift/s |
| FIFO ortalaması | 1 |
| LED darbe süresi ve çözünürlük | 411 µs, 18 bit |
| ADC aralığı | 4096 nA |
| RED ve IR akım yazmaçları | Başlangıçta 0x3C |
| I²C hızı ve OLED yenileme aralığı | 400 kHz, 60 ms |

Bir FIFO kaydında ilk üç bayt RED, sonraki üç bayt IR kanalına aittir. Kod 18 biti ayırır ve işlemciyi `update(ir, red)` sırasıyla çağırır. 32 kayıtlık FIFO bu ayarla yaklaşık 320 ms veri tutar. Taşma, en az 300 ms okuma aralığı veya I²C hatası ölçüm geçmişini temizler. Sensör bağlantısı kesildiğinde yazılım iki saniye arayla bağlantıyı yeniden dener. [MAX30102 veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf)

## Dalga, tepe ve BPM

1. IR 15.000'i geçince parmak algılanır. 10.000'in altına inince önceki sonuçlar temizlenir. İki eşiğin farklı olması, eşik çevresindeki dalgalanmaların ekranı sürekli değiştirmesini önler.
2. Her kanalda yavaş değişen DC tahmini çıkarılır. Ardından 0,5 Hz yüksek geçiren ve 4 Hz alçak geçiren dördüncü dereceden Butterworth filtreleri çalışır. İlk 200 örnek filtrelerin oturmasına ayrılır.
3. İşlemci, filtrelenmiş IR'yi ters çevirip tepe arar. Eşik, yavaşça azalan tepe genliğinin yarısıdır ve en az 12 sayımdır. Dalga eşik altına dönünce aday tepe değerlendirilir. Çizicideki atım işareti bu yüzden tepenin biraz sağında görülebilir.
4. 30–150 örnek aralığındaki adaylar önceki aralıkların medyanı ve tepe yüksekliğiyle denetlenir. Dört aralık kabul edilince BPM görünür. Son sekiz aralıktan en az beşi varsa en küçük ve en büyük değer atılır. BPM, 6000'in kalan aralıkların ortalamasına bölümüdür. Örneğin 80 örnek arayla gelen tepeler 75 BPM verir.
5. OLED her üç örnekten birini çizer. 128 sütun yaklaşık 3,84 saniyeyi gösterir. Genlik ekrana otomatik ölçeklenir. Dalga yüksekliğini sayısal olarak incelemek için Seri Çizici'yi kullan.

## SpO₂ tahmini

Son 400 filtrelenmiş örnek tutulur. En az 300 örnek ve geçerli BPM mevcutken saniyede bir hesaplama yapılır. RMS, sinyal karelerinin ortalamasının kareköküdür.

```text
R = (RMS_RED / DC_RED) / (RMS_IR / DC_IR)
PI (%) ≈ 100 × 2,828 × RMS_IR / DC_IR
SpO₂ (%) ≈ 110 − 25 × R
```

PI yaklaşık bir genlik göstergesidir. Bu prototip PI en az %0,10 ve R 0,2–1,6 arasındayken tahmini kabul eder. Üst sınır %100'dür. En az üç geçerli tahminden sonra son beş değerin medyanı gösterilir. Geçersiz hesaplamada tahmin geçmişi temizlenir.

**110 ve 25** deneysel katsayılardır. Modül, optik yerleşim ve ölçüm koşulları R ile doygunluk arasındaki ilişkiyi etkiler. [Analog Devices ölçüm profilleri](https://www.analog.com/media/en/technical-documentation/user-guides/max3010x-ev-kits-recommended-configurations-and-operating-profiles.pdf)

## Seri Monitör ve Seri Çizici

Bağlantıyı **115200 baud** olarak ayarla. Aşağıdaki küçük harflerden birini yaz ve gönder. Grafik için **Araçlar → Seri Çizici** ekranını aç. Port açıldığında ESP32 sıfırlanırsa çizicinin girişinden komutu tekrar gönder. Her açılışta dalgayı görmek için kodun başındaki `#define PLOT_SERIAL 0` satırında 0'ı 1 yapıp yeniden yükle.

| Komut | Çıktı |
|---|---|
| w | OLED ile aynı yönde dalga, uyarlamalı eşik ve kabul edilen tepe işareti |
| r | Ham RED ve IR |
| p | DC tahmini çıkarılmış iki kanal |
| f | Filtrelenmiş RED ve IR, iki kanalın özgün işaretiyle |
| d | Saniyelik teşhis satırı, varsayılan mod |
| m | BPM, SpO₂ ve sonuç bayrakları |
| c | Örnek numarası, FIFO okuma zamanı (ms), RED ve IR içeren CSV |
| x | Ölçümü ve FIFO'yu sıfırla |
| h | Komutları göster ve teşhis moduna dön |

Aynı FIFO grubundaki örneklerin okuma zamanı ortak olabilir. Kayıp yaşanmayan bir bölümde örneklerin zaman ekseni için sıra numarası farkını 100'e böl. Referans cihazla kıyaslama için [eşleştirilmiş ölçüm tablosunu](test.md) kullan.
