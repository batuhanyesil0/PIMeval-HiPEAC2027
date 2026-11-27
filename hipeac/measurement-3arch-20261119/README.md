# Tam ölçüm, 19 Kasım 2026: 3 sürüm × 3 mimari × 14 benchmark

## Sürümler

| Kod | Commit | Ne | Derlenmiş kopya |
| --- | --- | --- | --- |
| U | `19ae831` | Orijinal PIMeval (upstream) | `~/pim-baseline` |
| H | `48b0387` | Hızlı yollar (vektörleştirme, move) + eski thread havuzu | `build/H` |
| N | `6b4922e` | Hızlı yollar + yeni thread havuzu (probe dağıtımı) | `build/N` |

Mimariler: `BANK_LEVEL`, `FULCRUM`, `BITSIMD_V_AP` (bit-serial).
Makine: Apple M4 Pro, 12 çekirdek, 24 GB, yüksek güç modu, prizde. Ayrıntı `manifest.txt` içinde.

## Ne koştu

| Faz | Sürümler | Thread | Tekrar | Not |
| --- | --- | --- | --- | --- |
| `12T` | U, H, N | 12 | 1 ısınma + 5 | 14 benchmark |
| `1T` | U, H, N | 1 | 1 ısınma + 3 | relu hariç (çok uzun, host kodu) |
| `GRAIN` | N | 12 | 1 ısınma + 3 | `PIMEVAL_PAR_GRAIN_US` = 5, 10, 20, 40, 80; relu hariç |
| `DISPATCH` | N | 12 | 1 | `PIMEVAL_DISPATCH_STATS=1`: kaç komut seri/paralel, kaç yanlış karar |

Her tekrarda (mimari, benchmark) sırası ve sürüm sırası rastgele (tohum 20261119). Her koşudan önce ve sonra yalnız Terminal ve Finder açık ve ısıl kısıtlama yok; bozulan koşu tekrarlandı (konsol çıktısında `BOZULDU`).

## Dosyalar (MATLAB için hepsi düz CSV, ondalık ayırıcı nokta)

| Dosya | İçerik |
| --- | --- |
| `olcum/ham_olcum.csv` | 12T ve 1T fazlarının her koşusu, bir satır = bir koşu |
| `olcum/tarama_grain.csv` | GRAIN taraması, aynı sütunlar |
| `olcum/dagitim_sure.csv`, `olcum/dagitim_kararlari.csv` | DISPATCH geçişi: süreler ve karar sayaçları |
| `olcum/ozet_medyan.csv` | Isınma atılmış, (mimari, thread, benchmark, sürüm) başına medyan ve U'ya göre hızlanma |
| `olcum/ozet_geomean.csv` | Mimari ve thread başına geometrik ortalama U/H, U/N, H/N (brightness hariç) |
| `olcum/ozet_en_iyi_orijinale_gore.csv` | N (12T), orijinalin en iyi thread ayarına (12T ile 1T'nin hızlısı) göre |
| `olcum/ozet_tarama_grain.csv` | Grain değeri başına medyan, 20 µs'ye göre oran |
| `olcum/logs/` | Her koşunun tam çıktısı (`faz_rTekrar_mimari_benchmark_sürüm.log`) |
| `testler/`, `konsol_testler.txt` | Doğruluk testleri |

### `ham_olcum.csv` sütunları

| Sütun | Anlamı |
| --- | --- |
| `phase` | `12T` ya da `1T` |
| `threads` | 12 ya da 1 |
| `rep` | 0 = ısınma, 1..5 = sayılan tekrar |
| `warmup` | 1 = ısınma (analizde at) |
| `arch` | `BANK_LEVEL`, `FULCRUM`, `BITSIMD_V_AP` |
| `bench` | benchmark adı |
| `version`, `commit` | U/H/N ve commit |
| `grain_us` | yalnız GRAIN fazında dolu |
| `wall_s` | duvar saati süresi (s) |
| `user_s`, `sys_s` | kullanıcı ve kernel CPU zamanı (s, bütün thread'ler toplamı) |
| `maxrss_bytes` | en yüksek bellek kullanımı |
| `invol_cs` | zorunlu context switch sayısı |
| `exit` | çıkış kodu (`TIMEOUT` = 1 saati aştı) |
| `stats_hash` | modellenen PIM istatistiklerinin özeti: aynı (mimari, benchmark) için bütün sürümlerde aynı olmalı |
| `load1`, `start_time` | koşu başındaki sistem yükü ve saat |

## MATLAB'da okuma

```matlab
T = readtable('olcum/ham_olcum.csv', 'TextType', 'string');
T = T(T.warmup == 0 & T.exit == "0", :);
M = groupsummary(T, ["arch","threads","bench","version"], "median", "wall_s");
% ya da hazır özet:
O = readtable('olcum/ozet_medyan.csv', 'TextType', 'string');
```

## Yeniden çalıştırma

`zsh calistir.sh`: önce uygulamaları kapat (yalnız Terminal ve Finder açık kalsın), yoksa ölçüm bekler. Sonda `geri_ac.sh` kapatılanları geri açar (`onceki_durum/` içindeki listelerden).
