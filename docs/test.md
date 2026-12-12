# Donanım testleri ve referans karşılaştırması

Bir değişikliği değerlendirirken sürümü, kartı, sensör modülünü, aydınlatmayı, LED seviyesini ve gözlenen belirtileri kaydet. Bir seferde tek ayarı değiştir.

| Test | Uygulama | Kabul veya kayıt |
|---|---|---|
| I²C | I2CScanner'ı yükle | 0x57 ve 0x3C görünür |
| OLED | OLEDTest'i yükle | Çerçeve ve yazı okunur |
| FIFO hızı | d modunda 30 saniye arayla iki n değerini kaydet | Hedef 3000 çift (deneme toleransı 2940–3060). ovf, i2c ve timeout artışını kontrol et |
| Dalga | r, f ve w modlarını sırayla dene | İki kanalda tekrarlayan dalgaları ve her atım için bir işaret olup olmadığını incele |
| Parmak kaldırma | Sonuçlar görünürken parmağı çek ve tekrar yerleştir | Sonuçlar silinir, iki saniyelik oturma süresi yeniden başlar |
| Hareket | Parmağı kısa süre oynatıp sabitle | art=1 algılanırsa sonuçlar temizlenir, temiz sinyalle yeniden hesaplanır |
| Uzun çalışma | d modunda 10 dakika çalıştır | Kilitlenme veya beklenmedik hata sayacı artışı olmamalı |

## Sonuç görünmüyorsa

- **sensor=0 veya oled=0** görüyorsan tarama örneğiyle iki adresi tekrar kontrol et. Kabloları kontrol ettikten sonra ana kodu yeniden yükle.
- **finger=0** kalıyorsa `r` ile parmak varken ve yokken IR'yi ölç. Gerekirse [ana eskizde](../firmware/PulseOximeter/PulseOximeter.ino) 15.000 ve 10.000 sayımlık `PPG_FINGER_ON` ve `PPG_FINGER_OFF` eşiklerini kendi modülüne göre ayarla. İlk eşik daha yüksek olmalı.
- **sat=1** bir kanalın en az 260.000 sayım gördüğünü belirtir. Dış ışığı azalt, yerleşimi kontrol et. Gerekirse ilgili `LED_CURRENT_RED` veya `LED_CURRENT_IR` değerini küçük adımlarla düşür.
- **art=1** filtrelenmiş IR genliği DC seviyesinin %3'ünü aştığında görünür. Cihaz son aşımın ardından yaklaşık bir saniye bekler. Bu kontrol bazı hareketleri kaçırabilir.
- **validHR=0** ise `w` grafiğindeki dalganın eşiği düzenli geçip geçmediğine bak. `hist` kabul edilen aralık sayısıdır. En az dört aralık gerekir.
- **validHR=1 ve validO2=0** ise `fill` değerinin 300'e ulaştığını kontrol et. PI, R ve RED kanalını incele. Üç ardışık geçerli tahmin gerekir.
- **ovf, i2c, timeout** artışı sırasıyla FIFO kaybı riski, okuma hatası veya veri kesintisi anlamına gelir. **drops** seri porta aktarılamayan satırları sayar. Sorunlu bölümleri ölçüm karşılaştırmasından çıkar.

## Referans ölçümü

Dinlenme halindeki aynı kişide iki cihazı farklı parmaklara yerleştir. Cihazların oturmasını bekle. Her 10 saniyede bir iki cihazın gösterdiği sonuçları aynı anda kaydet. En az 10 kayıt topla. Prototip ölçümü geçersizse ilgili alanı boş bırak. Geçerli ölçüm oranı hesabına bu satır da katılır. Deneme sırasında oksijen düzeyini değiştirmeye çalışma. Sonuçları yalnızca eğitim amaçlı prototip karşılaştırması olarak değerlendir.

Yerel ve Git tarafından yok sayılan **measurements** klasörüne aşağıdaki başlıkla bir CSV kaydet. İsim, tanımlayıcı veya gerçek sağlık verisini herkese açık depoya yükleme.

~~~csv
time_s,prototype_bpm,reference_bpm,prototype_spo2,reference_spo2
~~~

~~~powershell
python tools/compare.py measurements/session.csv
~~~

Rapor her ölçüm için geçerli eşleşme oranını, ortalama mutlak farkı ve prototip eksi referans yönündeki ortalama farkı verir. SpO₂ farkı yüzde puandır. Referans cihazın modeli, zamanlama ve varsa geçersiz ölçüm nedeni formda belirtilir.
