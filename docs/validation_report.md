# Laporan Validasi & Sensitivitas — K13 Pengelolaan Kinerja UMKM

## Ruang lingkup
- Tahap 11: validasi independen skor dan analisis sensitivitas bobot (WHAT-IF).
- Dataset: `data/dataset_synthetic.csv` (30 record, sintetis/fiktif, seed 42).
- Bobot baseline aplikasi **tidak diubah**: M1 = 0.50/0.30/0.20, M2 = 0.50/0.30/0.20, `S = 0.50*M1 + 0.50*M2`.
- Tool C++17, standard library saja, tanpa `std::sort`/`std::find`/`std::list`/`std::stack`.

## Metode

### 1) Validasi independen (`tools/validate_independent.cpp`)
- Membaca `data/dataset_synthetic.csv` dengan parser CSV sederhana sendiri (tanpa memanggil modul skor `src/m1.cpp`, `src/m2.cpp`, `src/scoring.cpp`).
- Menghitung ulang field turunan M2: `keuntunganBersih = pendapatan-totalBiaya`, `efisiensiBiaya = keuntunganBersih/totalBiaya*100`, `marginKeuntungan = keuntunganBersih/pendapatan*100`.
- Menentukan min/max hanya dari record `status == VALID`.
- Normalisasi BENEFIT: `100*(x-min)/(max-min)`, atau 50 bila `max==min`.
- Agregasi: `M1 = 0.50*jual + 0.30*pertumbuhan + 0.20*frekuensi`, `M2 = 0.50*untung + 0.30*efisiensi + 0.20*margin`, `S = 0.50*M1 + 0.50*M2`.
- Membandingkan dengan output aplikasi (`computeAllScores` dari `src/ranking.cpp` yang memanggil modul M1/M2 aplikasi) per record VALID. Kriteria PASS: selisih mutlak terbesar < `1e-9`.

### 2) Analisis sensitivitas (`tools/sensitivity.cpp`)
- Mengambil skor `M1` dan `M2` per record VALID dari aplikasi (`computeAllScores`), lalu menghitung ulang `S` skenario WHAT-IF **tanpa mengubah aplikasi**.
- Skenario bobot (M1/M2): `0.40/0.60`, `0.50/0.50` (baseline kontrol), `0.60/0.40`.
- Pengurutan manual (selection sort) dengan tie-break sama: S desc, M1 desc (|delta|<=1e-9), ID asc.
- Metrik: top-5 tiap skenario, jumlah record berpindah peringkat vs baseline, pergeseran peringkat maksimum, Spearman rho sederhana pada peringkat.

## Hasil validasi independen

| Metrik | Hasil |
|---|---|
| Record dibaca | 30 |
| Record VALID | 30 |
| Record dibandingkan | 30 |
| Selisih terbesar (M1/M2/S) | 0.000000000 (ID=-, field=-) |
| Kriteria | selisih < 1e-9 |
| Hasil | **PASS** |

Output aktual:

```text
===== CMD: ./tools/validate_independent
Jumlah record dibaca: 30
Record VALID: 30
Aplikasi: Skor dihitung untuk 30 record VALID

Perbandingan (VALID saja):
ID        diffM1        diffM2        diffS
UMKM001  0.000000000  0.000000000  0.000000000
UMKM002  0.000000000  0.000000000  0.000000000
UMKM003  0.000000000  0.000000000  0.000000000
UMKM004  0.000000000  0.000000000  0.000000000
UMKM005  0.000000000  0.000000000  0.000000000
UMKM006  0.000000000  0.000000000  0.000000000
UMKM007  0.000000000  0.000000000  0.000000000
UMKM008  0.000000000  0.000000000  0.000000000
UMKM009  0.000000000  0.000000000  0.000000000
UMKM010  0.000000000  0.000000000  0.000000000
UMKM011  0.000000000  0.000000000  0.000000000
UMKM012  0.000000000  0.000000000  0.000000000
UMKM013  0.000000000  0.000000000  0.000000000
UMKM014  0.000000000  0.000000000  0.000000000
UMKM015  0.000000000  0.000000000  0.000000000
UMKM016  0.000000000  0.000000000  0.000000000
UMKM017  0.000000000  0.000000000  0.000000000
UMKM018  0.000000000  0.000000000  0.000000000
UMKM019  0.000000000  0.000000000  0.000000000
UMKM020  0.000000000  0.000000000  0.000000000
UMKM021  0.000000000  0.000000000  0.000000000
UMKM022  0.000000000  0.000000000  0.000000000
UMKM023  0.000000000  0.000000000  0.000000000
UMKM024  0.000000000  0.000000000  0.000000000
UMKM025  0.000000000  0.000000000  0.000000000
UMKM026  0.000000000  0.000000000  0.000000000
UMKM027  0.000000000  0.000000000  0.000000000
UMKM028  0.000000000  0.000000000  0.000000000
UMKM029  0.000000000  0.000000000  0.000000000
UMKM030  0.000000000  0.000000000  0.000000000

Dibandingkan: 30 record
Selisih terbesar: 0.000000000 (ID=-, field=-)
HASIL: PASS (kriteria: selisih < 1e-9)
===== EXIT:0
```

## Hasil analisis sensitivitas (WHAT-IF)

Baseline aplikasi (tetap): `S = 0.50*M1 + 0.50*M2`.

| Skenario | Top-5 (ID) | Pindah peringkat | Max shift | Spearman rho | Top-5 berubah |
|---|---|---:|---:|---:|---|
| 0.40/0.60 (lebih berat M2) | UMKM002, UMKM008, UMKM018, UMKM011, UMKM016 | 16/30 | 3 (UMKM009) | 0.991991 | YA |
| 0.50/0.50 (baseline) | UMKM002, UMKM011, UMKM008, UMKM018, UMKM029 | 0/30 | 0 | 1.000000 | TIDAK |
| 0.60/0.40 (lebih berat M1) | UMKM002, UMKM011, UMKM019, UMKM008, UMKM018 | 17/30 | 4 (UMKM019) | 0.987097 | YA |

Detail posisi baseline top-5:
- UMKM002 (rank 1): stabil #1 di semua skenario.
- UMKM011 (rank 2): turun ke #4 saat M2 diberi bobot lebih besar; tetap #2 saat M1 lebih besar.
- UMKM008 (rank 3): naik ke #2 saat M2 lebih besar; turun ke #4 saat M1 lebih besar.
- UMKM018 (rank 4): naik ke #3 saat M2 lebih besar; turun ke #5 saat M1 lebih besar.
- UMKM029 (rank 5): keluar dari top-5 pada skenario 0.40/0.60 (#6) dan 0.60/0.40 (#6).

Output aktual:

```text
===== CMD: ./tools/sensitivity
Skor dihitung untuk 30 record VALID

Baseline (aplikasi): S = 0.50*M1 + 0.50*M2
Top 5 baseline:
Rank  ID        Nama                    M1        M2         S
1     UMKM002   UMKM_Fiktif_2        99.83     87.71     93.77
2     UMKM011   UMKM_Fiktif_11       87.14     50.83     68.99
3     UMKM008   UMKM_Fiktif_8        62.02     68.81     65.41
4     UMKM018   UMKM_Fiktif_18       58.84     69.99     64.42
5     UMKM029   UMKM_Fiktif_29       61.46     62.85     62.16

=== Skenario WHAT-IF: S = 0.40*M1 + 0.60*M2 ===
Top 5:
Rank  ID        Nama                    M1        M2         S
1     UMKM002   UMKM_Fiktif_2        99.83     87.71     92.55
2     UMKM008   UMKM_Fiktif_8        62.02     68.81     66.09
3     UMKM018   UMKM_Fiktif_18       58.84     69.99     65.53
4     UMKM011   UMKM_Fiktif_11       87.14     50.83     65.35
5     UMKM016   UMKM_Fiktif_16       59.91     64.16     62.46
Record yang berpindah peringkat vs baseline: 16 dari 30
Top-5 berubah (komposisi/urutan): YA
Pergeseran peringkat maksimum: 3 (ID=UMKM009)
Spearman rho (peringkat baseline vs skenario): 0.991991
Posisi baseline top-5 pada skenario ini:
  UMKM002 baseline #1 -> skenario #1
  UMKM011 baseline #2 -> skenario #4
  UMKM008 baseline #3 -> skenario #2
  UMKM018 baseline #4 -> skenario #3
  UMKM029 baseline #5 -> skenario #6

=== Skenario WHAT-IF: S = 0.50*M1 + 0.50*M2 ===
Top 5:
Rank  ID        Nama                    M1        M2         S
1     UMKM002   UMKM_Fiktif_2        99.83     87.71     93.77
2     UMKM011   UMKM_Fiktif_11       87.14     50.83     68.99
3     UMKM008   UMKM_Fiktif_8        62.02     68.81     65.41
4     UMKM018   UMKM_Fiktif_18       58.84     69.99     64.42
5     UMKM029   UMKM_Fiktif_29       61.46     62.85     62.16
Record yang berpindah peringkat vs baseline: 0 dari 30
Top-5 berubah (komposisi/urutan): TIDAK
Pergeseran peringkat maksimum: 0 (ID=)
Spearman rho (peringkat baseline vs skenario): 1.000000
Posisi baseline top-5 pada skenario ini:
  UMKM002 baseline #1 -> skenario #1
  UMKM011 baseline #2 -> skenario #2
  UMKM008 baseline #3 -> skenario #3
  UMKM018 baseline #4 -> skenario #4
  UMKM029 baseline #5 -> skenario #5

=== Skenario WHAT-IF: S = 0.60*M1 + 0.40*M2 ===
Top 5:
Rank  ID        Nama                    M1        M2         S
1     UMKM002   UMKM_Fiktif_2        99.83     87.71     94.98
2     UMKM011   UMKM_Fiktif_11       87.14     50.83     72.62
3     UMKM019   UMKM_Fiktif_19       91.60     28.65     66.42
4     UMKM008   UMKM_Fiktif_8        62.02     68.81     64.74
5     UMKM018   UMKM_Fiktif_18       58.84     69.99     63.30
Record yang berpindah peringkat vs baseline: 17 dari 30
Top-5 berubah (komposisi/urutan): YA
Pergeseran peringkat maksimum: 4 (ID=UMKM019)
Spearman rho (peringkat baseline vs skenario): 0.987097
Posisi baseline top-5 pada skenario ini:
  UMKM002 baseline #1 -> skenario #1
  UMKM011 baseline #2 -> skenario #2
  UMKM008 baseline #3 -> skenario #4
  UMKM018 baseline #4 -> skenario #5
  UMKM029 baseline #5 -> skenario #6

Catatan: analisis WHAT-IF saja; bobot baseline aplikasi tetap 0.50/0.50.
===== EXIT:0
```

## Interpretasi singkat
- Validasi independen menunjukkan perhitungan M1/M2/S aplikasi cocok dengan perhitungan ulang terpisah (selisih 0.0, < 1e-9) pada 30 record VALID.
- Sensitivitas (WHAT-IF) menunjukkan peringkat relatif stabil pada puncak (UMKM002 konsisten #1) namun sebagian record tengah/atas bergeser ketika bobot M1/M2 diubah (16–17 dari 30 record berpindah, rho ~0.987–0.992). Ini menunjukkan hasil ranking sensitif terhadap preferensi bobot, sehingga bobot harus diperlakukan sebagai asumsi desain/rubrik eksplisit.
- Skenario 0.50/0.50 identik dengan baseline (kontrol, 0 perubahan).

## Keterbatasan
- Dataset sintetis/fiktif (30 record, seed 42); **bukan data nyata UMKM**, bukan bukti empiris, bukan dasar keputusan bisnis/keuangan nyata.
- Analisis sensitivitas hanya tiga skenario bobot agregasi M1/M2; tidak mengeksplorasi perubahan bobot indikator internal M1/M2 (dan bobot indikator baseline tetap sesuai spec).
- Spearman rho dihitung sederhana dari selisih peringkat (tanpa koreksi tie khusus); pada dataset ini tie peringkat tidak muncul pada hasil yang diamati.
- Validator independen membaca CSV dengan asumsi format yang sama dengan generator; validasi format/edge-case lain dicakup oleh test C++ (tahap 10).

## Perintah build/run (dari root)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tools/validate_independent.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/validate_independent
./tools/validate_independent

g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tools/sensitivity.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/sensitivity
./tools/sensitivity
```

## Regresi (ringkas, output asli)

```text
===== CMD: bash tests/e2e_menu.sh
PASS: build app
PASS: app keluar dengan exit 0
PASS: muat 30 record dataset
PASS: tampil semua data
PASS: hitung skor nyata
PASS: ranking peringkat 1 UMKM002 skor 93.77
PASS: tambah data
PASS: riwayat tampil ADD
PASS: riwayat tampil ID aksi
PASS: ubah data
PASS: riwayat tampil EDIT
PASS: hapus data
PASS: riwayat tampil DELETE
PASS: undo DELETE berhasil
PASS: cari ID setelah undo delete ditemukan
PASS: undo EDIT berhasil
PASS: undo ADD berhasil
PASS: cari ID setelah undo add tidak ada
PASS: undo saat kosong ditolak
PASS: simpan ke umkm_saved.csv
PASS: muat dari umkm_saved.csv
PASS: input non-angka ditolak
PASS: keluar lewat menu 0
PASS: EOF keluar dengan exit 0
PASS: EOF keluar dengan rapi
PASS: data/umkm_saved.csv tidak tertinggal
PASS: .tmp tidak tertinggal
PASS: binary app tidak tertinggal
E2E MENU PASSED
===== EXIT:0
```
