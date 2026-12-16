# Metode Perhitungan M2 — Keuangan (Tahap 07)

## Definisi field turunan (sudah dihitung tahap 04)
Modul M2 **tidak menghitung ulang** field turunan. `validateAndDerive()` (`src/umkm.cpp`) yang menghitung dan menyimpannya:

```text
keuntunganBersih = pendapatan - totalBiaya
efisiensiBiaya   = keuntunganBersih / totalBiaya * 100   // totalBiaya != 0
marginKeuntungan = keuntunganBersih / pendapatan * 100   // pendapatan != 0
```

Jika `totalBiaya == 0` atau `pendapatan == 0`, record berstatus `INVALID` dan tidak masuk perhitungan M2. Rugi (`keuntunganBersih < 0`, efisiensi/margin negatif) **tetap `VALID`** dan ikut normalisasi BENEFIT apa adanya.

## Rumus normalisasi (BENEFIT)
```text
score(x) = 100 * (x - min) / (max - min)   jika max != min
score(x) = 50                              jika max == min
```

- `min`/`max` dihitung **hanya dari record `VALID`** pada satu dataset/skenario yang sama.
- Presisi internal penuh; tidak ada pembulatan indikator sebelum agregasi. Tampilan ke pengguna 2 desimal.

## Bobot (total 100%)
| Indikator | Field yang dipakai | Bobot |
|---|---|---:|
| Keuntungan bersih | `keuntunganBersih` | 0.50 (50%) |
| Efisiensi biaya | `efisiensiBiaya` | 0.30 (30%) |
| Margin keuntungan | `marginKeuntungan` | 0.20 (20%) |

```text
M2 = 0.50 * skorKeuntunganBersih + 0.30 * skorEfisiensiBiaya + 0.20 * skorMargin
```

`0.50 + 0.30 + 0.20 = 1.0` (100%) dicek oleh `m2WeightsAreValid()`.

## Lokasi kode
- `src/m2.h`, `src/m2.cpp` — modul M2 mandiri: `scoreKeuntunganBersih()`, `scoreEfisiensiBiaya()`, `scoreMargin()`, `m2WeightsAreValid()`, `computeM2Scores(Node*)`.
- `src/scoring.h`, `src/scoring.cpp` — `normalizeBenefit()` bersama, dipakai M1 **dan** M2 (tanda tangan sama persis seperti sebelumnya di `src/m1.*`). Perilaku M1 tidak berubah.
- `computeM2Scores()` memakai dua traversal pointer: pertama mengumpulkan `min`/`max` dari record `VALID`, kedua mengisi `skorM2` pada record `VALID`. Record non-VALID dilewati dan tidak diubah; tanpa record `VALID` fungsi kembali tanpa perubahan.
- `src/ranking.cpp::computeAllScores()` masih **stub tahap 05**; penyambungan M1/M2 dan perhitungan `S` dilakukan tahap 08.

## Contoh perhitungan manual (4 record VALID)
Semua record `pendapatan = 1000`; turunan dihitung `validateAndDerive`.

| ID | Biaya | Keuntungan | Efisiensi (%) | Margin (%) |
|---|---:|---:|---:|---:|
| A | 500 | 500 | 100 | 50 |
| B | 800 | 200 | 25 | 20 |
| C | 600 | 400 | 66.666666... | 40 |
| D | 900 | 100 | 11.111111... | 10 |

`min`/`max`: keuntungan `[100, 500]`, efisiensi `[11.1111..., 100]`, margin `[10, 50]`.

| ID | sKu | sEff | sMar | M2 |
|---|---:|---:|---:|---:|
| A | 100 | 100 | 100 | `0.5*100 + 0.3*100 + 0.2*100 = 100` |
| B | 25 | 15.625 | 25 | `0.5*25 + 0.3*15.625 + 0.2*25 = 22.1875` |
| C | 75 | 62.5 | 75 | `0.5*75 + 0.3*62.5 + 0.2*75 = 71.25` |
| D | 0 | 0 | 0 | `0` |

Contoh rugi: `pendapatan=500`, `totalBiaya=1000` → `keuntungan=-500`, `efisiensi=-50`, `margin=-100`. Nilai negatif ini tetap `VALID`; dalam dataset satu skenario, record rugi mendapat skor lebih rendah daripada record untung terbaik.

## Asumsi
- Field turunan dari `validateAndDerive()` adalah sumber kebenaran; M2 hanya mengonsumsinya.
- `max == min` memberi skor 50 untuk seluruh record `VALID` pada indikator itu (menghindari pembagian nol).
- Rugi/efisiensi negatif/margin negatif tetap `VALID` dan dinormalisasi sebagai BENEFIT biasa, bukan diklampok ke nol.
- Normalisasi hanya dalam satu dataset/skenario; tidak membandingkan skor mentah lintas kelompok.

## Keterbatasan
- Modul ini hanya menghasilkan `skorM2`. Skor akhir `S = 0.50*M1 + 0.50*M2`, ranking aktual, dan integrasi menu belum dikerjakan pada tahap 07 (`computeAllScores()` tetap stub sampai tahap 08).
- Guard pembagian nol ada di validasi (tahap 04), bukan di modul M2; memanggil `computeM2Scores()` pada record dengan field turunan tidak konsisten berada di luar jaminan modul ini.
- Nilai di luar rentang `min`/`max` tidak diklampok; tidak terjadi pada pemanggilan internal karena `min`/`max` berasal dari record `VALID` yang sama.
- Jika total bobot diubah sehingga bukan 100%, `computeM2Scores()` berhenti dan tidak menulis skor.
- Formula/bobot/rubrik adalah rancangan simulasi UAS (data dictionary), bukan kebijakan resmi atau bukti empiris.
