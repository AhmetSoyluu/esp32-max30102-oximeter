# PPG, örnekleme ve Maxim hesabı

RED ve IR değerindeki yavaş değişim DC bileşenini oluşturur. Kalp atışıyla değişen kan hacmi her iki kanalda daha küçük AC dalgalanmaları üretir. Bu dalgalanmaları içeren optik sinyal PPG olarak adlandırılır.

## FIFO'dan OLED'e

1. MAX30102, RED ve IR modunda 100 çifti/s yapılandırılır. Dörder ardışık dönüşüm sensörde ortalanır ve FIFO'ya 25 çift/s yazılır. 411 µs darbe genişliği 18 bit örnek sağlar. Başlangıç LED değeri 60, ADC aralığı 4096 nA'dır. [MAX30102 veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf) · [SparkFun Example8](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library/blob/master/examples/Example8_SPO2/Example8_SPO2.ino)
2. Her FIFO kaydında ilk üç bayt RED, sonraki üç bayt IR'dir. Firmware 18 bitlik iki değeri aynı kayıttan çıkarır. FIFO taşması veya I²C okuma hatasında ölçüm penceresi temizlenir. OLED en fazla 250 ms'de bir yenilenir.
3. Parmak algılandıktan sonra 100 çift toplanır. İlk pencere yaklaşık dört saniyedir. Sonra her 25 yeni örnekte son 100 çift yeniden hesaplanır. Yakın ADC doygunluğu veya çok büyük sinyal sıçraması pencereyi temizleyebilir.
4. Maxim fonksiyonuna önce IR tamponu ve uzunluğu, ardından RED tamponu verilir. Algoritma IR vadileri arasındaki aralıktan BPM, RED ve IR AC/DC oranlarından SpO₂ tahmini çıkarır. Ekrandaki **--** ilgili sonucun kullanılamadığını gösterir. Seri teşhiste iki bayrak ayrı görülebilir. [Maxim algoritması](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library/blob/master/src/spo2_algorithm.cpp)

25 Hz bekleyen algoritmaya 100 çift/s akış verilirse 100 örnek, beklentinin dörtte biri sürede toplanır. Önce FIFO hızını ölç. LED akımı, fiziksel yerleşim veya filtre denemelerini bundan sonra yap.

## Seri Monitör ve Serial Plotter kullanımı

Arduino IDE'de **Araçlar → Seri Çizici** ekranını aç. Baud değerini 115200 yap. Çizicinin komut girişinden küçük harf gönder. Bir komut girişi görünmüyorsa Seri Monitör'de komutu gönderip çiziciye geç. Port değişimi kartı yeniden başlatırsa komutu çiziciden gönder veya eskizin outputMode başlangıç değerini geçici olarak değiştir.

| Komut | Çıktı |
|---|---|
| r | Ham RED ve IR değerleri |
| p | Yavaş DC tahmini giderilmiş RED ve IR |
| f | Yaklaşık 0,5–4 Hz bant geçiren PPG |
| d | FIFO hızı, kanal değerleri, pencere, iki bayrak, hata sayaçları |
| c | CSV halinde örnek sıra numarası, okuma zamanı, RED ve IR |
| m | BPM ve SpO₂ özeti |
| x / h | Ölçümü sıfırla / yardım |

1. Parmağın sensörde değilken **r** ile iki kanalın taban seviyesini not al.
2. Sensörü parmak ucunun ortasına yerleştir. Elini masaya dayayıp parmağını hafifçe temas ettir. **p** modunda 10–20 saniye boyunca tekrarlanan dalgaları ara.
3. **f** modunda aynı konumu tekrar dene. İki ikinci dereceden Butterworth bölümünün kesim frekansları 0,5 ve 4 Hz'dir. Filtre sadece seri grafikte çalışır. Maxim hesabı ham RED/IR penceresini kullanır.
4. **d** ile pencerenin 100'e ulaştığını ve FIFO hızının 25'e yakın olduğunu doğrula. CSV'deki okuma zamanı bir grup FIFO verisinin ESP32 tarafından okunduğu anı gösterir. Bir grubun örnekleri aynı milisaniyeyi paylaşabilir.



## Maxim kaynak kodu

Projede MAXREFDES117 algoritmasının SparkFun 1.1.2 üzerinden alınan sürümü kullanılır. Pencerenin sonunda düzleşen bir tepe için dizi sınırı kontrolü eklenmiştir. Bu düzeltme otomatik testte aynı örnek dizisiyle kontrol edilir.
