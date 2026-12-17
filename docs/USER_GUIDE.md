# USER_GUIDE — K13 Pengelolaan Kinerja UMKM

Panduan ini menjelaskan menu console C++17. Contoh keluaran diambil dari eksekusi nyata aplikasi (input terpipa, 2026-12-17).

## Menjalankan

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/*.cpp -o app
./app
```

Aplikasi memuat otomatis: prioritas `data/umkm_saved.csv`, fallback `data/dataset_synthetic.csv`.

## Menu

```text
=== K13 - Pengelolaan Kinerja UMKM ===
1. Muat data (prioritas umkm_saved.csv, fallback dataset_synthetic.csv)
2. Muat ulang dataset sumber (data/dataset_synthetic.csv)
3. Tampilkan semua data
4. Tambah data UMKM
5. Ubah data UMKM
6. Hapus data UMKM
7. Cari data UMKM (ID/Nama)
8. Hitung skor (M1, M2, S)
9. Tampilkan ranking (VALID saja)
10. Tampilkan riwayat aksi (stack)
11. Undo aksi terakhir (stack pop)
12. Simpan data ke data/umkm_saved.csv
0. Keluar
Pilihan:
```

## Contoh alur (nyata)

### 1) Muat data (menu 1)
Input: `1`
```text
Muat berhasil: 30 record dari data/dataset_synthetic.csv
```

### 2) Hitung skor (menu 8)
Input: `8`
```text
Pilihan: Skor dihitung untuk 30 record VALID
ID        Nama                    M1        M2         S
UMKM001   UMKM_Fiktif_1         1.07      7.28      4.17
UMKM002   UMKM_Fiktif_2        99.83     87.71     93.77
UMKM003   UMKM_Fiktif_3        39.01     33.96     36.48
UMKM004   UMKM_Fiktif_4        39.01     33.96     36.48
...
```

### 3) Tampilkan ranking (menu 9, VALID saja)
Input: `9` (ranking memanggil hitung skor dulu)
```text
Pilihan: Skor dihitung untuk 30 record VALID
Rank ID        Nama                    M1        M2         S              Status
1    UMKM002   UMKM_Fiktif_2        99.83     87.71     93.77               VALID
2    UMKM011   UMKM_Fiktif_11       87.14     50.83     68.99               VALID
3    UMKM008   UMKM_Fiktif_8        62.02     68.81     65.41               VALID
4    UMKM018   UMKM_Fiktif_18       58.84     69.99     64.42               VALID
5    UMKM029   UMKM_Fiktif_29       61.46     62.85     62.16               VALID
6    UMKM016   UMKM_Fiktif_16       59.91     64.16     62.04               VALID
7    UMKM019   UMKM_Fiktif_19       91.60     28.65     60.12               VALID
...
```

Catatan: UMKM003 dan UMKM004 punya skor identik; tie-break ID asc menempatkan UMKM003 sebelum UMKM004.

### 4) Tampilkan semua data (menu 3)
Menampilkan seluruh record (termasuk status/catatan). Contoh baris (dari eksekusi nyata):
```text
UMKM002  UMKM_Fiktif_2       500.00     35.00     120   60000000.00   36000000.00   24000000.00     66.67     40.00  VALID
```

### 5) Tambah data (menu 4)
Field yang diminta: ID, Nama usaha, Jumlah penjualan, Pertumbuhan penjualan (%), Frekuensi transaksi, Pendapatan, Total biaya. Contoh input:
```text
ID: UMKM999
Nama usaha: Warung Contoh
Jumlah penjualan: 100
Pertumbuhan penjualan (%): 5
Frekuensi transaksi: 10
Pendapatan: 1000000
Total biaya: 700000
```
- ID hanya huruf/angka/-/_ (spasi depan/belakang ditolak). ID duplikat ditolak.
- Nama kosong / mengandung koma/kutip/newline ditolak (aman untuk CSV).
- Nilai numerik tidak valid (teks/kosong/nan/inf) => aksi dibatalkan.
- Nilai di luar aturan (negatif untuk penjualan/frekuensi/pendapatan/biaya, totalBiaya==0, pendapatan==0) => record disimpan sebagai `INVALID` (tidak masuk ranking) dengan catatan.
- Aksi ADD yang berhasil dicatat ke stack (bisa di-undo).

### 6) Ubah data (menu 5)
Masukkan ID target lalu isi field baru. Aksi EDIT yang berhasil dicatat ke stack (sebelum/sesudah untuk undo).

### 7) Hapus data (menu 6)
Masukkan ID target. Aksi DELETE yang berhasil dicatat ke stack (record + posisi untuk undo).

### 8) Cari data (menu 7)
Submenu: cari berdasarkan ID atau Nama (Linear Search manual). Hasil menampilkan record dan status/catatan.

### 9) Riwayat aksi (menu 10) / Undo (menu 11)
- Menu 10 menampilkan isi stack LIFO (aksi terbaru di atas).
- Menu 11 melakukan pop + undo (ADD dibatalkan dengan hapus, EDIT dikembalikan, DELETE dipulihkan ke posisi asal).
- Stack maks 100; dikosongkan saat muat data sukses. Muat gagal tidak mengubah stack/data aktif.
Contoh (stack kosong):
```text
Pilihan: Riwayat kosong.
...
Pilihan: Riwayat kosong, tidak ada aksi yang bisa di-undo.
```

### 10) Simpan data (menu 12)
Menyimpan ke `data/umkm_saved.csv` secara atomik (tulis `.tmp` lalu rename). Memeriksa error tulis.

### 11) Muat ulang dataset sumber (menu 2)
Memuat ulang `data/dataset_synthetic.csv` (replace-after-success; stack dikosongkan bila sukses).

### 12) Keluar (menu 0)
Keluar dari aplikasi. Data tidak otomatis disimpan kecuali sudah menu 12.

## Catatan validasi
- `DATA_INCOMPLETE`: field wajib kosong/numerik kosong (bukan 0).
- `INVALID`: nilai di luar aturan (negatif tidak sah, totalBiaya==0, pendapatan==0, ID/nama tidak sah, non-finite).
- Hanya `VALID` yang dihitung skornya dan masuk ranking.

## Batasan
- Data sintetis (30 record, seed 42), bukan data nyata.
- Formula/bobot adalah simulasi UAS (data dictionary), bukan kebijakan resmi/bukti empiris.
- Demo web (`web/index.html`) adalah pelengkap statis; implementasi utama C++17.
