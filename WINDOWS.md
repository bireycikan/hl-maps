# Windows'ta devam

Bu belge, projeye Windows bilgisayarda kaldığı yerden devam etmek için yazıldı. Son güncelleme: 12 Aralık 2026.

## Şu anki durum

**Hazır**

- `dist/valve/maps/aphelion.bsp` derlendi (SDHLT 1.3.1). Sızıntı yok, ek WAD gerekmiyor, BSP limitleri %10'un altında.
- `.map` üzerinde kontrol programı bütün testleri geçti: asansörler, merdivenler, EVA atlaması, çukurdan köprüye
  çıkış, doğma noktaları, eşya konumları ve tetikleyici bağlantıları.

**Henüz yapılmadı**

- Harita **gerçek oyunda hiç açılmadı**. Fizik testleri kendi yazdığımız simülasyonda yapıldı.
- Derlenmiş `.bsp` ayrıca doğrulanmadı. Testler `.map` dosyası üzerinde çalıştı.
- Oyundaki ışık seviyesi görülmedi. `onizleme/` görüntüleri oyundan değil, kontrol programından.
- `derle.ps1` Windows'ta denenmedi, Mac'te yazıldı.

## Sıradaki iş: oyunda dene

Derleme gerekmez, `.bsp` repoda hazır.

1. `dist\valve` içindekileri Half-Life'ın `valve` klasörüne kopyala. Genelde:
   `C:\Program Files (x86)\Steam\steamapps\common\Half-Life\valve`
2. Oyunu `-console -dev` seçenekleriyle başlat, konsola yaz:

       deathmatch 1
       maxplayers 8
       map aphelion

3. Kontrol listesi:

   - [ ] Harita açılıyor, konsolda eksik ses veya sprite hatası yok
   - [ ] Gökyüzü görünüyor, yüzler arasında kopukluk yok
   - [ ] Işık uygun: hiçbir oda fazla karanlık veya patlak değil
   - [ ] İki asansör de alt kattan ve halkadan üst kata çıkarıyor
   - [ ] Üç merdivende takılma yok
   - [ ] Çukurda yerçekimi düşük, halkaya ve üst kata çıkınca normale dönüyor
   - [ ] Dışarıda gauss platformuna atlanabiliyor, boşluğa düşen ölüyor
   - [ ] Kontrol odasındaki düğme: siren ve yazı, 8. saniyede kalkanlar, içeridekiler ölüyor, 13,5. saniyede açılıyor
   - [ ] Kalkan kapanırken kapı aralığında duran oyuncu sıkışmıyor, ölüyor
   - [ ] Siren ve rüzgar sesi 13,5. saniyede susuyor
   - [ ] Can ve zırh şarjları çalışıyor
   - [ ] `r_speeds 1`: reaktör bölmesinde wpoly kabaca 1500'ün altında

Ses dosyalarını kontrol edecek oyun kurulumu yoktu. `ambience/siren.wav`, `ambience/wind2.wav` ve
`ambience/labdrone2.wav` adları hafızadan yazıldı. Eksik olan çıkarsa `src/build_map.py` içinde değiştir.

Kalkan açıkken rüzgar ve siren döngüye girmiyorsa dosyada döngü işareti yoktur, döngülü bir sesle değiştir.

## Windows'ta derleme kurulumu

Yalnızca haritayı değiştireceksen gerekir.

1. Python 3'ü kur: https://www.python.org/downloads/ (ek paket gerekmez).
2. `sdhlt-v1.3.1.zip` dosyasını indir ve aç: https://github.com/seedee/SDHLT/releases/tag/v1.3.1
3. Repo klasöründe PowerShell aç (yolu kendi klasörüne göre değiştir):

       powershell -ExecutionPolicy Bypass -File derle.ps1 -Tools C:\sdhlt-v1.3.1\tools\Win64

Çıktı `dist\valve\maps\aphelion.bsp`, derleme günlüğü `build\aphelion.log`. Mac'te derleme yarım dakikadan kısa sürdü.

`aphelion.map` üretilen bir dosyadır. Elle (J.A.C.K., TrenchBroom) düzenlersen `derle.ps1` üzerine yazar.
Kalıcı değişiklikleri `src/build_map.py` içinde yap.

### İsteğe bağlı: kontrol programı ve gökyüzü

İkisi de C++17 ister. Visual Studio'nun "x64 Native Tools" komut isteminde, repo klasöründe, `derle.ps1` bir kez çalıştıktan sonra:

    cl /O2 /std:c++17 /EHsc /Fe:build\check.exe /Fo:build\ src\check.cpp
    build\check.exe build\aphelion.map build\tex

    cl /O2 /std:c++17 /EHsc /Fe:build\sky.exe /Fo:build\ src\sky.cpp
    build\sky.exe dist\valve\gfx\env\aphelion

Bu komutlar da Windows'ta denenmedi. Gökyüzü dosyaları repoda hazır olduğundan `sky` yalnızca gökyüzünü değiştirirken gerekir.

## Nerede ne değişir

| İstek | Yer (`src/build_map.py`) |
|---|---|
| Oda, koridor, kapı | `shell()` ve `BAY_OPENINGS` |
| Köprü, kasa, tabela, lamba | `decor()` |
| Silah, cephane, doğma noktası | `entities()` sonu: `I(...)` satırları ve `info_player_deathmatch` |
| Gövde delinmesi zamanlaması | `entities()` içindeki `mm_breach` ve `mm_clear` |
| Işık gücü | `lamp(...)` ve `light(...)` çağrılarının son sayısı, `light_environment`, `info_texlights` |
| Dokular ve renkler | `src/textures.py` |

Işık genel olarak karanlıksa tek tek oynamadan önce `derle.ps1` içindeki RAD satırına `-scale 1.5` gibi bir değer ekle.

## Değiştirirken bozulmaması gerekenler

- **Asansör itişi 800'ün üstünde kalmalı** (şu an 1060). Havadayken dikey `trigger_push` yerçekimine karşı ivme gibi çalışır.
- **Asansör tabanı 32 birim çukur kalmalı.** Yerde duran oyuncuyu dikey itiş kaldırmaz. Çukur, oyuncuyu havada bırakır.
- **Asansör tepesindeki yatay itiş kalmalı.** Havada kendi başına kazanılan hız yaklaşık 30 birim/sn, üst kata geçmeye yetmez.
- **`trigger_gravity` kendiliğinden sıfırlanmaz.** Çukurdan çıkan her yolda `gravity 1` alanı olmalı. Düşük yerçekimi alanına
  değmemeli, çünkü ikisine birden dokunan oyuncuda hangisinin geçerli olacağı belirsizdir.
- **Kalkan yerine `func_door` kullanma.** `wait` değeri 0 veya üstü olan kapı, araya biri girince geri açılır ve zamanlama bozulur.
- **Reaktör bölmesine doğma noktası koyma.** Gövde delinmesi sırasında doğan oyuncu hemen ölür.
- **Bir `multi_manager` en fazla 16 hedef alır.** `mm_breach` şu an 13 hedefli.

## Tasarım kararları

Tasarım, Claude ile Gemini (Neon High) arasında iki turluk bir tartışmayla belirlendi:

- Küçük hava kilidi tuzağı yerine bütün haritayı etkileyen tek mekanik: gövde delinmesi.
- Düşük yerçekimi yalnızca reaktör çukurunda. Dışarıda normal, yoksa her isabet oyuncuyu boşluğa atar.
- Gauss en riskli yerde (dışarıda). Egon yok, küçük haritada fazla baskın.
- Güçlü eşyalar dağıtıldı: crossbow üstte, 357 altta, longjump çukurda, RPG köprüde.
- Asansörler ortadaki katta durmaz, doğrudan üst kata çıkar. Halkaya merdivenle gidilir.
