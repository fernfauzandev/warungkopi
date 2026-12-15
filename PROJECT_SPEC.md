# PROJECT_SPEC.md — K13 Pengelolaan Kinerja UMKM

## 1. Identitas
- **Kode/Nama kelompok:** K13 — Pengelolaan Kinerja UMKM
- **Modul:** M1-Penjualan, M2-Keuangan
- **Formula skor akhir:** `S = 0.50*M1 + 0.50*M2`
- **Jenis aplikasi:** Console/menu teks (C++17, g++)
- **Dataset:** Tepat 30 record sintetis, fiktif, seed default `42`, reproducible

### Sumber spesifikasi yang digunakan
- `00_README.md` (aturan umum paket UAS)
- `01_analisis_spesifikasi.md` (spesifikasi kasus K13 & aturan tahap 01)
- **Dokumen pembagian kelompok resmi & workbook data dictionary:** TIDAK DITEMUKAN di workspace pada saat tahap 01. Isi spesifikasi K13 (indikator/bobot/formula/catatan domain) disalin apa adanya dari `01_analisis_spesifikasi.md`. Jika dokumen resmi tersedia, wajib verifikasi silang sebelum tahap berikutnya.

## 2. Masalah
UMKM fiktif perlu cara sederhana untuk mengevaluasi kinerja usaha berdasarkan data penjualan dan keuangan periode yang seragam. Penilaian manual rawan tidak konsisten, sulit diranking, dan sulit menelusuri riwayat perubahan. Dibutuhkan aplikasi simulasi yang menghitung skor terukur, menghasilkan ranking yang dapat dijelaskan, serta mendemonstrasikan materi algoritma/struktur data RPS.

## 3. Tujuan
1. Mengelola 30 data UMKM sintetis (tampil/tambah/ubah/hapus/cari) secara terstruktur.
2. Menghitung skor M1 (Penjualan) dan M2 (Keuangan) dengan normalisasi min–maks dan bobot yang ditetapkan.
3. Menghasilkan skor akhir `S` dan ranking UMKM yang VALID secara transparan.
4. Mengintegrasikan 6 materi RPS (sorting, searching, pointer, singly linked list, stack, call stack) dalam fungsi nyata.
5. Menyediakan bukti pengujian dan demo web statis yang parity dengan logika C++17.

## 4. Aktor
- **Pengguna/Dosen penguji (operator console):** menjalankan menu, input data/perintah, melihat hasil perhitungan & ranking.
- **Pengembang (tim K13):** memelihara source, menjalankan build/test, mendokumentasikan bukti.

## 5. Ruang lingkup
### Termasuk (fitur inti)
- Dataset 30 record UMKM sintetis dibuat oleh `tools/generate_data.cpp` (seed 42) dan disimpan ke `data/dataset_synthetic.csv`; file ini adalah dataset sumber dan hanya dibaca (tidak ditimpa oleh aplikasi utama). Aplikasi utama tidak menghasilkan dataset secara acak saat runtime.
- CRUD record melalui singly linked list manual.
- Validasi status record: `VALID`, `DATA_INCOMPLETE`, `INVALID`.
- Perhitungan skor indikator (normalisasi min–maks), skor modul M1/M2, skor akhir S.
- Sorting manual untuk ranking (descending S, tie-break: M1 desc lalu ID asc) dan tampilan terurut lain yang dibutuhkan.
- Searching manual berdasarkan kunci yang ditentukan (mis. ID/nama UMKM).
- Stack LIFO manual untuk riwayat aksi (mis. undo/log aksi).
- Simpan/muat data ke file teks (file handling): simpan ke `data/umkm_saved.csv`; muat dari `data/umkm_saved.csv` jika ada, jika belum ada dari `data/dataset_synthetic.csv`.
- Tampilan tabel/skor dengan 2 desimal.

### Tidak termasuk (non-fitur)
- Database server, web backend, API eksternal, atau layanan berbayar.
- Data nyata/identitas asli UMKM/perorangan.
- Rekomendasi bisnis/keuangan nyata, prediksi, atau klaim empiris.
- Penggunaan `std::sort`, `std::find`, `std::list`, `std::stack` sebagai pengganti implementasi manual.
- Fitur AI/runtime inferensi lain selain Big Pickle (untuk pengembangan); aplikasi akhir tidak memanggil AI.

## 6. Kebutuhan fungsional (ringkas)
- FR1: `tools/generate_data.cpp` menghasilkan tepat 30 record dataset sintetis (seed 42) ke `data/dataset_synthetic.csv` (dataset sumber, read-only bagi aplikasi utama); aplikasi utama memuat dataset tersebut saat dijalankan.
- FR2: Sistem menampilkan daftar record beserta status validasi.
- FR3: Sistem menambah, mengubah, menghapus record (CRUD) pada singly linked list manual.
- FR4: Sistem mencari record dengan searching manual dan menampilkan hasil.
- FR5: Sistem memvalidasi record (range/kosong) dan menetapkan status `VALID`/`DATA_INCOMPLETE`/`INVALID`.
- FR6: Sistem menghitung skor indikator (benefit, min–maks), skor M1, M2, dan S hanya untuk record VALID.
- FR7: Sistem mengurutkan ranking secara manual (S desc; tie-break M1 desc lalu ID asc) dan menampilkan hasil.
- FR8: Sistem mencatat aksi ke stack LIFO manual dan dapat menampilkan/membatalkan sesuai desain.
- FR9: Sistem menyimpan data ke `data/umkm_saved.csv` (tidak menimpa `data/dataset_synthetic.csv`). Sistem memuat data dari `data/umkm_saved.csv` jika ada; jika belum ada, memuat dari `data/dataset_synthetic.csv`.
- FR10: Sistem menampilkan menu dan menangani input tidak valid dengan aman (tidak crash).

## 7. Kebutuhan nonfungsional
- NF1: Dapat dikompilasi dengan `g++ -std=c++17` di Codespaces (Linux).
- NF2: Deterministik untuk seed/algoritma yang sama.
- NF3: Kode modular (fungsi/file terpisah), mudah dibaca, tanpa secret.
- NF4: Tidak bergantung library non-standar/berbayar.
- NF5: Output skor ditampilkan 2 desimal; presisi internal tidak dibulatkan dini.

## 8. Spesifikasi data K13 (disalin dari 01_analisis_spesifikasi.md)

### Modul & indikator
| Modul | Indikator | Bobot | Satuan | Arah | Rubrik/metode |
|---|---|---:|---|---|---|
| M1 | Jumlah penjualan | 50% | unit/periode | BENEFIT | Jumlah unit lebih tinggi dalam periode seragam |
| M1 | Pertumbuhan penjualan | 30% | % | BENEFIT | Pertumbuhan lebih tinggi; nilai negatif tetap valid |
| M1 | Frekuensi transaksi | 20% | transaksi/periode | BENEFIT | Transaksi lebih banyak dalam periode seragam |
| M2 | Keuntungan bersih | 50% | Rp/periode | BENEFIT | Pendapatan dikurangi seluruh biaya pada periode yang sama |
| M2 | Efisiensi biaya | 30% | % | BENEFIT | Keuntungan bersih/total biaya×100; biaya didefinisikan konsisten |
| M2 | Margin keuntungan | 20% | % | BENEFIT | Keuntungan bersih/pendapatan×100 |

**Catatan domain khusus:** Seluruh usaha dan transaksi fiktif. Pastikan rumus tidak membagi nol; rugi/pertumbuhan negatif tetap direpresentasikan secara benar dan dinormalisasi dalam dataset.

**Agregasi:** untuk setiap modul, `M = Σ((bobot indikator/100) × skor indikator 0–100)`. Jumlah bobot indikator per modul harus tepat 100%. Formula akhir kelompok diterapkan setelah modul valid.

### Formula/aturan skor
- BENEFIT: `score = 100 * (x - min) / (max - min)`.
- COST: `score = 100 * (max - x) / (max - min)` (tidak dipakai K13 saat ini; semua indikator BENEFIT).
- Jika `max == min`, tetapkan skor 50 untuk seluruh record indikator tersebut dan jelaskan.
- Normalisasi min–maks dilakukan di antara 30 record dalam satu dataset dan satu skenario yang sama.
- Skor indikator dihitung dulu (presisi internal), baru diagregasi ke M1/M2 lalu S. Tampilkan 2 desimal.

## 9. Model data (rancangan tahap 01)
Field minimum per record (nama final dapat disesuaikan saat implementasi, makna tetap):
- `id` (string/int unik, mis. UMKM001)
- `namaUsaha` (string fiktif)
- `jumlahPenjualan` (number, unit/periode) — M1
- `pertumbuhanPenjualan` (number, %, boleh negatif) — M1
- `frekuensiTransaksi` (number, transaksi/periode) — M1
- `pendapatan` (number, Rp/periode) — field sumber M2
- `totalBiaya` (number, Rp/periode) — field sumber M2
- `keuntunganBersih` (number, Rp/periode, boleh negatif/rugi) — M2, dihitung: `pendapatan - totalBiaya`
- `efisiensiBiaya` (number, %) — M2, dihitung: `keuntunganBersih / totalBiaya * 100`
- `marginKeuntungan` (number, %) — M2, dihitung: `keuntunganBersih / pendapatan * 100`
- `status` (enum: VALID / DATA_INCOMPLETE / INVALID)
- `catatanStatus` (string alasan)

Catatan:
- `pendapatan` dan `totalBiaya` adalah field sumber yang disimpan; `keuntunganBersih`, `efisiensiBiaya`, dan `marginKeuntungan` dihitung dari field sumber (bukan diisi acak terpisah) agar konsisten.
- Jika `totalBiaya == 0` atau `pendapatan == 0` maka record = `INVALID` dengan catatan alasan (mencegah pembagian nol pada efisiensi/margin).
- Representasi struct: `struct Candidate` (menyimpan field data di atas) dan `struct Node` untuk singly linked list (`Candidate data; Node* next;`) dengan pointer `head`.

Sumber dataset: `tools/generate_data.cpp` menghasilkan tepat 30 record sintetis fiktif (seed 42) dan menulis ke `data/dataset_synthetic.csv`. `data/dataset_synthetic.csv` adalah dataset sumber (read-only bagi aplikasi utama; tidak ditimpa). Aplikasi utama saat start memuat dari `data/umkm_saved.csv` jika ada, jika tidak ada dari `data/dataset_synthetic.csv`; perintah Simpan menulis ke `data/umkm_saved.csv`. Aplikasi utama tidak generate acak saat runtime.

## 10. Status data & aturan validasi
| Status | Makna | Contoh | Masuk perhitungan/ranking |
|---|---|---|---|
| `VALID` | Semua field sumber/indikator yang dibutuhkan ada dan dalam rentang/definisi valid | semua nilai terisi, `totalBiaya != 0` dan `pendapatan != 0` | YA |
| `DATA_INCOMPLETE` | Ada field wajib kosong/tidak diketahui | pertumbuhanPenjualan kosong | TIDAK |
| `INVALID` | Nilai di luar rentang/definisi mustahil/inkonsisten yang ditetapkan | frekuensi transaksi negatif; `totalBiaya == 0` atau `pendapatan == 0` | TIDAK |

Aturan tambahan:
- Kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan 0).
- Nilai negatif yang bermakna domain (rugi, pertumbuhan negatif) = VALID jika masih dalam definisi indikator.
- Pembagian nol: jika `totalBiaya == 0` atau `pendapatan == 0` maka record ditandai `INVALID` dengan catatan alasan (mencegah pembagian nol pada efisiensiBiaya/marginKeuntungan); tidak crash.
- Record `DATA_INCOMPLETE`/`INVALID` tetap ditampilkan tapi diberi label dan dikecualikan dari min/max normalisasi dan ranking.

## 11. Input — Proses — Output (IPO)
| Input | Proses | Output |
|---|---|---|
| Pilihan menu user | Routing menu (call stack) | Tampilan hasil/aksi |
| File `data/umkm_saved.csv` (jika ada) atau `data/dataset_synthetic.csv` (sumber, read-only) | Muat CSV, validasi status, simpan ke singly linked list | Daftar record + status |
| Data record baru/ubah | Validasi, insert/update node via pointer | Record tersimpan/terbarui |
| Kunci pencarian (ID/nama) | Linear search manual | Record ditemukan/tidak |
| Perintah hitung skor | Normalisasi min–maks antar VALID, hitung M1/M2/S | Tabel skor (2 desimal) |
| Perintah ranking | Selection sort manual desc by S; tie-break M1 desc lalu ID asc | Tabel ranking VALID |
| Aksi CRUD/perubahan | Push ke stack LIFO | Riwayat/undo tersedia |
| Perintah Simpan | File handling: tulis ke `data/umkm_saved.csv` (tidak menimpa `data/dataset_synthetic.csv`) | `data/umkm_saved.csv` tersimpan |
| Perintah Muat | File handling: baca `data/umkm_saved.csv` jika ada, else `data/dataset_synthetic.csv` | Data termuat ke linked list |

## 12. Pemetaan 6 materi RPS ke fungsi nyata

| Materi RPS | Wujud di aplikasi (rencana konkret) | Lokasi fungsi (rencana nama) |
|---|---|---|
| Sorting manual (Selection Sort) | Urutkan array/list tampilan ranking berdasarkan S desc; tie-break M1 desc lalu ID asc; bisa juga urut by ID | `selectionSortByScoreDesc(...)`, `selectionSortById(...)` |
| Searching manual (Linear Search) | Cari UMKM berdasarkan ID atau nama | `linearSearchById(...)`, `linearSearchByName(...)` |
| Pointer | Node singly linked list (pointer `next`), `head` pointer, passing by pointer/reference untuk update data, swap saat sort | `Node* head`, parameter `Node*`/`Candidate*`, fungsi `swapCandidateData(...)` |
| Singly Linked List manual | Struktur data utama penyimpanan record dinamis (singly, `head` + `next`, tanpa `prev`); operasi insert/delete/traverse | `struct Candidate`, `struct Node { Candidate data; Node* next; }`, `appendNode`, `deleteNode`, `printList` |
| Stack LIFO manual | Riwayat aksi (push saat add/edit/delete), tampil riwayat, undo pop | `struct Stack`, `push`, `pop`, `peek`, `isEmpty` |
| Call Stack | Rantai pemanggilan bertingkat: `main()` -> `runMenu()` -> `handleRanking()` -> `computeScores()` -> `normalizeBenefit()`; dapat dijelaskan dan ditelusuri | seluruh modul fungsi; didokumentasikan di tahap 05/08/10 |

Catatan: nama fungsi final dapat menyesuaikan saat implementasi, tetapi keberadaan materi harus nyata dan dapat dibuktikan. Struktur inti menggunakan `struct Candidate` (data) dan `struct Node` (singly linked list: `Candidate data; Node* next;`, tanpa `prev`).

## 13. Risiko & mitigasi
| Risiko | Dampak | Mitigasi |
|---|---|---|
| Pembagian nol (`totalBiaya==0` / `pendapatan==0`) | Crash/hasil salah | Validasi sebelum hitung; set status `INVALID` + catatan alasan |
| Data kosong dianggap 0 | Skor bias | Pakai status `DATA_INCOMPLETE` |
| Min==max | Pembagian nol normalisasi | Skor 50 semua record pada indikator tersebut |
| Nilai negatif (rugi/pertumbuhan turun) | Salah tafsir | Tetap VALID jika sesuai definisi; normalisasi min–maks menangani rentang |
| Tie skor akhir sama | Ranking tidak stabil/ambigu | Tie-break: S desc, lalu M1 desc, lalu ID asc |
| Inkonsistensi C++ vs web demo | Nilai beda | TEST_PARITY.md, test vector sama |
| Big Pickle limit / kuota Codespaces habis | Pekerjaan terhenti | FULL STOP, catat PROGRESS.md |
| Dokumen sumber resmi tidak ada | Salah asumsi | Catat kendala; verifikasi saat dokumen tersedia |

## 14. Batasan
- C++17 standard library saja, console.
- Tepat 30 record sintetis fiktif, seed 42.
- `data/dataset_synthetic.csv` dibuat oleh `tools/generate_data.cpp` dan bersifat sumber/read-only (tidak ditimpa aplikasi). Simpan aplikasi menulis ke `data/umkm_saved.csv`; muat memprioritaskan `data/umkm_saved.csv` lalu fallback ke `data/dataset_synthetic.csv`.
- Tanpa secret/credential di repo.
- Tanpa biaya/billing.
- Satu tahap per prompt; tidak lanjut tanpa instruksi pengguna.

## 15. Acceptance criteria tahap 01
- [x] Sumber yang tersedia dibaca (`00_README.md`, `01_analisis_spesifikasi.md`); sumber tidak tersedia dilaporkan jujur.
- [x] `PROJECT_SPEC.md` berisi masalah, tujuan, aktor, ruang lingkup, fitur/non-fitur, FR/NFR, IPO, status data, risiko, batasan, acceptance criteria.
- [x] Definisi indikator/satuan/bobot/arah/formula/catatan K13 disalin tanpa mengubah bobot.
- [x] Pemetaan 6 materi RPS ke fungsi aplikasi nyata ada.
- [x] Status `VALID`/`DATA_INCOMPLETE`/`INVALID` didefinisikan; hanya VALID dihitung/diranking.
- [x] `AGENTS.md` berisi aturan kerja OpenCode.
- [x] `PROGRESS.md` berisi 12 tahap.
- [x] Tidak ada coding fitur.

## 16. Asumsi (dicatat, bukan dikarang sebagai fakta sumber)
- A1: "Dokumen pembagian kelompok & workbook data dictionary" yang dimaksud prompt tidak ada di workspace; spec K13 dari `01_analisis_spesifikasi.md` diperlakukan sebagai sumber kerja tahap ini.
- A2: Skema field detail (nama kolom final/tipe presisi) akan difinalkan saat tahap 03; makna indikator tetap sesuai tabel di atas.
- A3: Kategori label performa (mis. Baik/Cukup/Kurang) belum didefinisikan di sumber yang tersedia; jika dibutuhkan, harus ditetapkan sebagai rubrik eksplisit yang disepakati sebelum simulasi (tidak diberi angka diam-diam).
