# aphelion

Half-Life Deathmatch haritası, 2-10 oyuncu. Parçalanmış bir ayın yörüngesindeki istasyon.

## Harita

| Bölüm | Kat | Ne var |
|---|---|---|
| Reaktör bölmesi | 0-640 | Ortada reaktör, dört köprü, tabanda düşük yerçekimi. Çukurda longjump, köprüde RPG |
| Alt tüneller (doğu/batı) | 0 | 357, pompalı, satchel. Asansör ve merdiven buradan çıkar |
| Ana halka | 192 | Kuzeyde kontrol odası, güneyde can ve zırh şarjı |
| Üst kat | 384 | Crossbow, hornet gun, snark. Reaktöre bakan balkon |
| Uzay yürüyüşü (kuzey dışı) | 192 | Gauss. Düşen ölür |

**Gövde delinmesi:** Kontrol odasındaki düğme sireni başlatır. 8 saniye sonra reaktör bölmesinin bütün
çıkışları kalkanla kapanır ve içeride kalan herkes ölür. 13,5. saniyede kalkanlar iner. Düğme 60 saniyede bir çalışır.

**Asansörler** içine yürüyünce yukarı iter ve doğrudan üst kata çıkarır.

## Derleme

Derlenmiş harita `dist/valve/maps/aphelion.bsp` içinde hazır. Haritayı değiştirirsen yeniden derle:

- **Windows:** `derle.ps1`. Kurulum, projenin son durumu ve yapılacaklar: **[WINDOWS.md](WINDOWS.md)**
- **macOS/Linux:** `./derle.sh <sdHLCSG, sdHLBSP, sdHLVIS ve sdHLRAD'ın bulunduğu klasör>`

Derleyici: [SDHLT](https://github.com/seedee/SDHLT) 1.3.1.

## Sunucuya kurulum

1. `dist/valve` içindekileri sunucunun `valve` klasörüne kopyala.
2. `mapcycle.txt` dosyasına `aphelion` satırını ekle veya konsola `changelevel aphelion` yaz.
3. Arkadaşların haritayı bağlanırken indirebilsin diye `server.cfg` içinde `sv_allowdownload 1` olsun.
   Dokular `.bsp` içine gömülür. Gökyüzü dosyalarını `aphelion.res` indirtir.

`sv_gravity 800` varsayılır. Daha yüksek değerde asansörler çalışmaz.

## Dosyalar

- `aphelion.map`, `aphelion.wad`: harita kaynağı (Valve 220) ve dokuları. J.A.C.K. veya TrenchBroom ile açılabilir.
- `src/`: haritayı, dokuları ve gökyüzünü üreten kod, ayrıca kontrol programı
- `dist/valve/`: sunucuya kopyalanacak dosyalar
- `onizleme/`: kontrol programının çizdiği görüntüler. Oyun içi görüntü değildir
