# Donanım testleri ve referans karşılaştırması

Bir değişikliği değerlendirirken sürümü, kartı, sensör modülünü, aydınlatmayı, LED seviyesini ve gözlenen belirtileri kaydet. Bir seferde tek ayarı değiştir.

| Test | Uygulama | Kabul veya kayıt |
|---|---|---|
| I²C | I2CScanner'ı yükle | 0x57 ve 0x3C görünür |
| OLED | OLEDTest'i yükle | Çerçeve ve yazı okunur |
| FIFO hızı | d modunda 30 saniye ara ile iki n değerini kaydet | Fark yaklaşık 750 çift (735–765). fifo, i2c ve timeout artışını kaydet |
| Yerleşim | r ve p modlarında 15 saniye sabit tut | İki kanalda tekrarlayan dalgalar aranır |
| Sonucu silme | Ölçüm varken parmağı kaldır, sonra geri koy | Eski sonuç temizlenir. Yeni 100 çiftle yeniden hesaplanır |
| Hareket | Kısa süre parmağı oynat, sonra sabitle | Dalga değişimini ve validHR/validO2 durumlarını kaydet |
| Uzun çalışma | d modunda 10 dakika çalıştır | Kilitlenme veya beklenmedik sayaç artışı olmamalı |

## Geçersiz ölçümde

- **Sensor/I2C hatasi** görüyorsan iki adresi tekrar tara. Ortak GND, SDA/SCL sırası ve modül beslemesini kontrol et.
- **Pencere dolmuyor** ise IR değerini parmaksız ve parmakla karşılaştır. Parmak algılama eşikleri başlangıçta 12.000 ve 9.000 sayımdır. Parmağın yerleşimi doğrulandığı halde bu eşikler modülüne uymuyorsa [measurement.hpp](../firmware/PulseOximeter/src/measurement.hpp) içindeki iki eşiği ölçülen değerlere göre ayarla.
- **clip=1** görüyorsan baskıyı, dış ışığı ve LED seviyesini kontrol et. **red/ir** değerleri 262.143 civarında kalıyorsa LED değerini küçük adımlarla düşür.
- **validHR=0, validO2=0** ise önce **p** modunda tekrarlanan PPG dalgalarını ara. **validHR=1, validO2=0** ise RED kanalını da incele. Sabit konumda iki kanalın kırpılmadan birlikte değişmesini bekle.
- **fifo, i2c veya timeout artıyorsa** önce kısa kablo, sağlam temas ve uygun I²C pull-up ile tekrarla. Hata sırasında kaydedilen verileri karşılaştırmadan çıkar.

## Referans ölçümü

Dinlenme halindeki aynı kişide iki cihazı farklı parmaklara yerleştir. Cihazların oturmasını bekle. Her 10 saniyede bir iki cihazın gösterdiği sonuçları aynı anda kaydet. En az 10 kayıt topla. Prototip ölçümü geçersizse ilgili alanı boş bırak; geçerli ölçüm oranı hesabına bu satır da katılır. Deneme sırasında oksijen düzeyini değiştirmeye çalışma. Sonuçları yalnızca eğitim amaçlı prototip karşılaştırması olarak değerlendir.

Yerel ve Git tarafından yok sayılan **measurements** klasörüne aşağıdaki başlıkla bir CSV kaydet. İsim, tanımlayıcı veya gerçek sağlık verisini herkese açık depoya yükleme.

~~~csv
time_s,prototype_bpm,reference_bpm,prototype_spo2,reference_spo2
~~~

~~~powershell
python tools/compare.py measurements/session.csv
~~~

Rapor her ölçüm için geçerli eşleşme oranını, ortalama mutlak farkı ve prototip eksi referans yönündeki ortalama farkı verir. SpO₂ farkı yüzde puandır. Referans cihazın modeli, zamanlama ve varsa geçersiz ölçüm nedeni formda belirtilir.
