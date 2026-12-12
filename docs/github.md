# GitHub kullanımı ve yeni sürüm yayınlama

## Kaynak kodunu al ve doğrula

~~~powershell
git clone https://github.com/AhmetSoyluu/esp32-max30102-oximeter.git
Set-Location esp32-max30102-oximeter
python tools/check.py --install
~~~

Komut satırı testi için Python 3, G++ ve Arduino CLI gerekir. Windows'ta betik Arduino IDE'nin varsayılan kurulumundaki CLI'ı da bulur. Farklı bir konum kullanıyorsan **--cli** ile tam yolu ver. **--install** derleme bağımlılıklarını hazırlar. Sonraki çalıştırmalarda **python tools/check.py** yeterlidir. Yalnızca sentetik C++ testleri için **--native-only** ekle.

GitHub Actions, push ve pull request sonrasında ana firmware'i ve iki tanı örneğini ESP32 için derler. RED/IR sırası, kayan pencere, bayraklar, temizleme, gerçek Maxim algoritmasının sentetik girdileri ve filtre frekans tepkisi de otomatik testlerle denetlenir.

## Değişiklik gönder

1. Depoyu GitHub'da **Fork** et ve kendi kopyanı klonla. Depoya yazma yetkin varsa doğrudan projenin bir dalında çalışabilirsin.
2. **git switch -c duzeltme/ppg** ile dal aç.
3. Rehberle birlikte kodu güncelle, **python tools/check.py** çalıştır ve **git status** ile dosyaları kontrol et.
4. **git add** ile ilgili dosyaları seç. **git commit -m "PPG tanisini iyilestir"** ve **git push -u origin duzeltme/ppg** çalıştır.
5. GitHub'da **Compare & pull request** seçeneğini aç. Kart modelini ve geçilen testleri açıklamaya ekle. Donanım bulguları için ölçüm raporu şablonunu kullan.

## Projeyi ilk kez herkese açık yayınla

Bu adımlar yerel bir projeden kendi GitHub deponu oluşturmak içindir. Önce otomatik testleri çalıştır ve paylaşılacak dosyaları incele. Ölçüm CSV dosyalarını, kişisel bilgileri ve erişim anahtarlarını dışarıda bırak.

~~~powershell
git init -b main
git status --short
git add README.md LICENSE CHANGELOG.md CONTRIBUTING.md .gitignore .github docs examples firmware tests tools
git diff --cached --stat
git commit -m "Ilk ESP32 oksimetre prototipi"
gh auth login
gh repo create esp32-max30102-oximeter --public --source . --remote origin --push
gh run list --branch main
~~~

GitHub Actions başarılı olduktan sonra **gh release create v0.1.0 --target main --prerelease --title "v0.1.0 Prototip" --notes-file CHANGELOG.md** ile ön sürümü oluştur. GitHub CLI kullanmıyorsan GitHub'da **New repository → Public** ile boş depo oluştur ve ekrandaki **push an existing repository** komutlarını çalıştır. [GitHub CLI depo oluşturma kılavuzu](https://cli.github.com/manual/gh_repo_create)
