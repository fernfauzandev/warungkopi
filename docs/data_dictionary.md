# Data Dictionary — dataset_synthetic.csv (K13)

## Identitas dataset
- File: `data/dataset_synthetic.csv`
- Sumber: dihasilkan oleh `tools/generate_data.cpp` (C++17, `<random>`)
- `data_origin`: `SYNTHETIC`
- `seed`: `42` (default)
- Jumlah record: **tepat 30** (semua `VALID` pada dataset utama)
- Periode: 1 periode seragam (fiktif) per record

## Kolom

| Kolom | Tipe | Satuan | Batas aturan/desain | Rentang aktual dataset (30 record) | Keterangan |
|---|---|---|---|---|---|
| `id` | string | - | `UMKM001`-`UMKM030`, unik | UMKM001..UMKM030 | ID UMKM fiktif |
| `namaUsaha` | string | - | non-kosong | UMKM_Fiktif_1..UMKM_Fiktif_30 | Nama usaha fiktif |
| `jumlahPenjualan` | number (2 desimal) | unit/periode | >= 0 | 20.00 .. 500.00 | Indikator M1 (BENEFIT) |
| `pertumbuhanPenjualan` | number (2 desimal) | % | boleh negatif (nilai numerik) | -22.04 .. 35.00 | Indikator M1 (BENEFIT); negatif = turun, tetap VALID |
| `frekuensiTransaksi` | integer | transaksi/periode | >= 0 | 5 .. 121 | Indikator M1 (BENEFIT) |
| `pendapatan` | number (2 desimal) | Rp/periode | > 0; 0 => INVALID | 1500000.00 .. 60000000.00 | Field sumber M2 |
| `totalBiaya` | number (2 desimal) | Rp/periode | > 0; 0 => INVALID | 840466.67 .. 39333530.64 | Field sumber M2 |
| `keuntunganBersih` | number (2 desimal) | Rp/periode | boleh negatif | -4526047.03 .. 24000000.00 | Turunan: `pendapatan - totalBiaya` |
| `efisiensiBiaya` | number (2 desimal) | % | terdefinisi jika `totalBiaya != 0` | -20.00 .. 105.68 | Turunan: `keuntunganBersih / totalBiaya * 100` |
| `marginKeuntungan` | number (2 desimal) | % | terdefinisi jika `pendapatan != 0` | -25.00 .. 51.38 | Turunan: `keuntunganBersih / pendapatan * 100` |
| `status` | enum string | - | `VALID`/`DATA_INCOMPLETE`/`INVALID` | VALID (30/30) | Status validasi |
| `catatanStatus` | string | - | kosong atau alasan | kosong (30/30) | Alasan status |
| `data_origin` | string | - | `SYNTHETIC` atau `MANUAL` (nilai lain tetap dimuat apa adanya) | SYNTHETIC (30/30) pada dataset sumber | Asal data; record tambah manual memakai `MANUAL` |
| `seed` | integer | - | integer (dataset sumber: `42`; manual: `0`) | 42 (30/30) pada dataset sumber | Seed generator / penanda record manual |

## Distribusi generator (tools/generate_data.cpp)

### Komposisi record
- **UMKM001–UMKM005**: diisi manual sebagai kasus uji terkontrol (batas rendah/tinggi, pertumbuhan negatif, rugi, tie).
- **UMKM006–UMKM030**: dibangkitkan dari `std::mt19937` dengan seed `42`.

### Distribusi/aturan pembangkitan (UMKM006–UMKM030)
| Variabel/parameter | Distribusi/aturan |
|---|---|
| `jumlahPenjualan` | Uniform integer 20–500 (unit/periode) |
| `hargaUnit` (internal) | Uniform real 25.000–120.000 (Rp/unit) |
| `pendapatan` | `jumlahPenjualan * hargaUnit` |
| `costRatio` (internal) | Uniform real 0,45–1,25; **+0,05 bila `pertumbuhanPenjualan < 0`** (pola skenario, bukan kausalitas empiris) |
| `totalBiaya` | `pendapatan * costRatio` (costRatio > 1,0 menghasilkan rugi) |
| `pertumbuhanPenjualan` | Basis dari level penjualan: `((jumlahPenjualan - 260) / 260) * 20` + noise uniform ±8; lalu di-clamp ke -30..40 |
| `frekuensiTransaksi` | `round(jumlahPenjualan/4) + noise` (noise uniform integer ±3), minimum 1 |

### Ringkasan min/max aktual (hasil generate, seed 42)
- `jumlahPenjualan`: 20.00 .. 500.00
- `pertumbuhanPenjualan`: -22.04 .. 35.00
- `frekuensiTransaksi`: 5 .. 121
- `pendapatan`: 1,500,000.00 .. 60,000,000.00
- `totalBiaya`: 840,466.67 .. 39,333,530.64
- `keuntunganBersih`: -4,526,047.03 .. 24,000,000.00
- `efisiensiBiaya`: -20.00 .. 105.68
- `marginKeuntungan`: -25.00 .. 51.38

## Relasi yang dibangun (bukan kausalitas empiris)
- `pendapatan` dibentuk dari `jumlahPenjualan * hargaUnit`.
- `totalBiaya` dibentuk dari `pendapatan * costRatio` (costRatio > 1 menghasilkan rugi).
- `pertumbuhanPenjualan` dikaitkan secara probabilistik dengan level `jumlahPenjualan` + noise (bukan hubungan kausal empiris).
- `frekuensiTransaksi` dikaitkan dengan `jumlahPenjualan` (orde ~jumlah/4) + noise.
- Saat pertumbuhan negatif, costRatio diberi penyesuaian +0,05 (pola skenario, bukan bukti empiris).
- `keuntunganBersih`, `efisiensiBiaya`, `marginKeuntungan` **dihitung** dari field sumber (tidak diacak terpisah).

## Variasi uji yang disertakan (dalam 30 record VALID)
- Nilai batas/rendah: UMKM001 (penjualan 20, frekuensi 5, pertumbuhan -20%).
- Nilai tinggi: UMKM002 (penjualan 500, frekuensi 120, pertumbuhan 35%).
- Rugi/pertumbuhan negatif (VALID): UMKM001, UMKM005, dan record hasil generate dengan costRatio > 1.
- Tie-case: UMKM003 dan UMKM004 memiliki nilai indikator/sumber identik (berpotensi S & M1 sama, tie-break ID asc).

## Aturan validasi (sesuai PROJECT_SPEC/design)
- `DATA_INCOMPLETE`: field wajib kosong/tidak diketahui.
- `INVALID`: `totalBiaya == 0` atau `pendapatan == 0` (pembagian nol), atau nilai di luar definisi (negatif untuk field yang tidak boleh negatif, termasuk `pendapatan < 0` / `totalBiaya < 0`).
- Record `DATA_INCOMPLETE`/`INVALID` tidak masuk normalisasi min-max dan tidak masuk ranking. Dataset utama ini tidak mengandung record tersebut; jika dibutuhkan uji invalid/incomplete, gunakan fixture terpisah (tahap pengujian).

## Keterbatasan & reproduksibilitas
- Data fiktif/simulasi UAS; bukan data UMKM nyata, bukan bukti empiris, bukan rekomendasi bisnis.
- Distribusi disederhanakan untuk keperluan pengujian algoritma.
- Normalisasi min-max sensitif terhadap nilai ekstrem dalam dataset.
- **Reproduksibilitas:** seed sama (`42`) + algoritma sama menghasilkan dataset identik pada lingkungan compiler/library yang sama (mis. g++/libstdc++ yang sama). Urutan/hasil distribusi `<random>` dapat berbeda antar implementasi compiler/standard library yang berbeda.
