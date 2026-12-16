# Metode Perhitungan M1 — Penjualan (Tahap 06)

## Rumus normalisasi (BENEFIT)
Semua indikator M1 berarah BENEFIT: nilai lebih besar = skor lebih tinggi.

```text
score(x) = 100 * (x - min) / (max - min)     jika max != min
score(x) = 50                                jika max == min
```

- `min`/`max` dihitung **hanya dari record `VALID`** pada dataset/skenario yang sama.
- Record `DATA_INCOMPLETE`/`INVALID` tidak ikut menentukan `min`/`max` dan skor `M1`-nya tidak diubah.
- Presisi internal dipertahankan penuh (tanpa pembulatan indikator sebelum agregasi); tampilan ke pengguna 2 desimal.

## Bobot (total 100%)
| Indikator | Field | Bobot |
|---|---|---:|
| Jumlah penjualan | `jumlahPenjualan` | 0.50 (50%) |
| Pertumbuhan penjualan | `pertumbuhanPenjualan` | 0.30 (30%) |
| Frekuensi transaksi | `frekuensiTransaksi` | 0.20 (20%) |

```text
M1 = 0.50 * skorJumlahPenjualan + 0.30 * skorPertumbuhan + 0.20 * skorFrekuensi
```

`0.50 + 0.30 + 0.20 = 1.0` (100%) dicek oleh `m1WeightsAreValid()`.

## Lokasi kode
- `src/m1.h`, `src/m1.cpp` — modul M1 mandiri (tidak menumpuk di `src/umkm.cpp`).
- `normalizeBenefit()` kini berada di `src/scoring.h`/`src/scoring.cpp` (bersama M2, tanda tangan tidak berubah); `src/m1.h` menyertakan `scoring.h` agar pemanggil lama tetap bekerja. `scoreJumlahPenjualan()`, `scorePertumbuhan()`, `scoreFrekuensi()`, `m1WeightsAreValid()`, `computeM1Scores()` tetap di `src/m1.*`.
- Perilaku dan angka M1 tidak berubah setelah refactor normalisasi bersama.
- `computeM1Scores(Node* head)` melakukan satu traversal pointer untuk mencari `min`/`max` dari record VALID, lalu satu traversal lagi untuk mengisi `skorM1` pada record VALID. Record non-VALID dilewati.
- `src/ranking.cpp::computeAllScores()` masih **stub tahap 05**; pemanggilan modul M1/M2 dari ranking/menu dilakukan di tahap 07/08.

## Contoh perhitungan manual (4 record VALID)
Data:

| ID | Jual | Tumbuh (%) | Freq |
|---|---:|---:|---:|
| V1 | 100 | 10 | 20 |
| V2 | 200 | -10 | 10 |
| V3 | 150 | 0 | 30 |
| V4 | 150 | 5 | 20 |

`min`/`max`: JUAL `[100, 200]`, TUMBUH `[-10, 10]`, FREQ `[10, 30]`.

| ID | sJual | sTumbuh | sFreq | M1 |
|---|---:|---:|---:|---:|
| V1 | 0 | 100 | 50 | `0.5*0 + 0.3*100 + 0.2*50 = 40.0` |
| V2 | 100 | 0 | 0 | `0.5*100 + 0.3*0 + 0.2*0 = 50.0` |
| V3 | 50 | 50 | 100 | `0.5*50 + 0.3*50 + 0.2*100 = 60.0` |
| V4 | 50 | 75 | 50 | `0.5*50 + 0.3*75 + 0.2*50 = 57.5` |

Contoh lain: jika hanya satu record VALID (atau semua nilai indikator identik), `max == min` pada ketiga indikator sehingga semua skor indikator = 50 dan `M1 = 50`.

## Asumsi
- Pertumbuhan negatif tetap `VALID` dan dinormalisasi sebagai BENEFIT biasa (bukan dibuang/diklampok ke 0).
- `max == min` berarti seluruh record VALID pada indikator itu mendapat skor 50 (menghindari pembagian nol); aturan ini dijelaskan di dokumentasi dan diuji.
- Normalisasi memakai rentang dalam satu dataset/skenario yang sama; tidak membandingkan skor mentah lintas kelompok.
- Status record berasal dari validasi tahap 04; modul M1 tidak mengubah status, field sumber, `skorM2`, atau `skorAkhir`.

## Keterbatasan
- Modul ini **hanya** menghasilkan `skorM1`. Skor akhir `S`, ranking aktual, dan integrasi menu belum dihitung (computeAllScores tetap stub sampai tahap 08); M2 dihitung modul terpisah `src/m2.*` pada tahap 07.
- Nilai di luar rentang `min`/`max` tidak diklampok; hal ini tidak terjadi pada pemanggilan internal karena `min`/`max` diambil dari record VALID yang sama.
- Jika bobot diubah secara tidak konsisten (total bukan 100%), `computeM1Scores()` berhenti dan tidak menulis skor; konfigurasi bobot tidak diubah dalam simulasi ini.
- Formula/bobot merupakan rancangan simulasi UAS (data dictionary), bukan kebijakan resmi atau bukti empiris.
