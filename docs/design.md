# Desain — K13 Pengelolaan Kinerja UMKM

## 0. Rujukan & batasan
- Sumber spesifikasi: `00_README.md`, `01_analisis_spesifikasi.md`, `PROJECT_SPEC.md` (revisi setelah review). Dokumen pembagian kelompok resmi & workbook data dictionary **tidak tersedia** di workspace; tidak ada isi yang dikarang.
- Kelompok/modul: K13 — M1 Penjualan, M2 Keuangan. Formula akhir: `S = 0.50*M1 + 0.50*M2` (bobot/formula tidak diubah).
- Dataset: tepat 30 record sintetis fiktif, seed 42. Dibuat oleh `tools/generate_data.cpp` ke `data/dataset_synthetic.csv` (sumber, read-only bagi aplikasi). Aplikasi utama memuat CSV (tidak generate acak saat runtime).
- File kerja aplikasi: Simpan -> `data/umkm_saved.csv`. Muat -> `data/umkm_saved.csv` jika ada, jika tidak ada fallback ke `data/dataset_synthetic.csv`. Muat ulang dataset sumber -> paksa baca `data/dataset_synthetic.csv`.
- Implementasi target: C++17, console, standard library saja. Tidak ada source code aplikasi pada tahap 02.

## 1. IPO keseluruhan

| Komponen | Isi |
|---|---|
| **Input** | (1) File CSV (`data/umkm_saved.csv` prioritas, fallback `data/dataset_synthetic.csv`; atau muat ulang sumber). (2) Pilihan menu pengguna. (3) Data CRUD (tambah/ubah/hapus) dari keyboard. (4) Kunci pencarian (ID/nama). (5) Perintah simpan/muat/keluar. |
| **Proses** | (1) Muat CSV secara transaksional ke singly linked list sementara; jika format rusak (jumlah kolom salah/teks di kolom angka) -> gagal dengan laporan nomor baris, tanpa record parsial, data aktif tidak berubah; jika sukses ganti list aktif. (2) Tampilkan data + status. (3) CRUD via pointer pada node. (4) Hitung field turunan M2 (`keuntunganBersih`, `efisiensiBiaya`, `marginKeuntungan`) dari field sumber (`pendapatan`, `totalBiaya`) dengan guard divide-by-zero/negatif-sumber. (5) Hitung skor indikator BENEFIT (min-max antar record VALID), agregasi M1/M2, hitung S. (6) Ranking: panggil hitung skor lalu Selection Sort manual (S desc, tie-break M1 desc dengan toleransi 1e-9, lalu ID asc). (7) Linear Search manual by ID/nama. (8) Push aksi ke Stack LIFO; undo/pop sesuai desain. (9) Simpan ke `data/umkm_saved.csv`. |
| **Output** | (1) Tabel data UMKM + status (`VALID`/`DATA_INCOMPLETE`/`INVALID`). (2) Tabel skor (M1, M2, S, 2 desimal). (3) Tabel ranking VALID. (4) Hasil pencarian. (5) Riwayat aksi stack. (6) File `data/umkm_saved.csv`. (7) Pesan error/validasi yang jelas (termasuk nomor baris CSV saat muat gagal). |

## 2. IPO per modul

### 2.1 Modul M1 — Penjualan (bobot modul 50% ke S)

| Aspek | Detail |
|---|---|
| Input indikator | `jumlahPenjualan` (unit/periode), `pertumbuhanPenjualan` (%), `frekuensiTransaksi` (transaksi/periode) |
| Arah | Semua BENEFIT |
| Bobot indikator | Jumlah penjualan 50%, Pertumbuhan penjualan 30%, Frekuensi transaksi 20% (total 100%) |
| Validasi | Field wajib ada (bukan kosong). `jumlahPenjualan >= 0` (bilangan). `frekuensiTransaksi >= 0` (integer/bilangan >=0). `pertumbuhanPenjualan` boleh negatif (VALID) jika terisi numerik. Kosong -> `DATA_INCOMPLETE`. Di luar definisi (mis. frekuensi negatif, jumlah negatif) -> `INVALID`. |
| Proses | Ambil nilai `x` tiap indikator dari record VALID. Hitung `min`/`max` per indikator di antara record VALID pada dataset/skenario yang sama. Skor indikator: `score = 100 * (x - min) / (max - min)`; jika `max == min` maka `score = 50` (semua VALID pada indikator itu, dijelaskan). `M1 = 0.50*skorJumlah + 0.30*skorPertumbuhan + 0.20*skorFrekuensi`. |
| Output | Skor indikator M1 (internal presisi penuh), skor M1 (tampil 2 desimal). |

### 2.2 Modul M2 — Keuangan (bobot modul 50% ke S)

| Aspek | Detail |
|---|---|
| Input field sumber | `pendapatan` (Rp/periode), `totalBiaya` (Rp/periode) |
| Field turunan (dihitung) | `keuntunganBersih = pendapatan - totalBiaya` (Rp/periode, boleh negatif/rugi). `efisiensiBiaya = keuntunganBersih / totalBiaya * 100` (%). `marginKeuntungan = keuntunganBersih / pendapatan * 100` (%). |
| Arah | Semua BENEFIT (termasuk saat rugi: nilai lebih kecil/lebih negatif memberi skor lebih rendah secara alami lewat min-max) |
| Bobot indikator | Keuntungan bersih 50%, Efisiensi biaya 30%, Margin keuntungan 20% (total 100%) |
| Validasi | Field sumber wajib ada. `pendapatan` dan `totalBiaya` harus numerik. Jika `pendapatan < 0` atau `totalBiaya < 0` -> `INVALID`. Jika `totalBiaya == 0` atau `pendapatan == 0` -> `INVALID` dengan catatan alasan (mencegah pembagian nol pada efisiensi/margin). Kosong -> `DATA_INCOMPLETE`. Nilai negatif untuk keuntungan bersih/efisiensi/margin yang berasal dari rugi adalah VALID selama sumber valid dan penyebut tidak nol. |
| Proses | Hitung field turunan dulu (setelah validasi sumber). Normalisasi min-max per indikator di antara record VALID: `score = 100 * (x - min) / (max - min)`; jika `max == min` maka `score = 50`. `M2 = 0.50*skorKeuntunganBersih + 0.30*skorEfisiensiBiaya + 0.20*skorMarginKeuntungan`. |
| Output | Nilai turunan + skor indikator M2 (internal presisi penuh), skor M2 (tampil 2 desimal). |

### 2.3 Agregasi akhir
- `S = 0.50*M1 + 0.50*M2` (hanya record VALID).
- Record `DATA_INCOMPLETE`/`INVALID` tidak dihitung, tidak masuk normalisasi min-max, tidak masuk ranking; tetap ditampilkan dengan label/status.

Catatan muat CSV (transaksional): ID kosong atau ID duplikat dalam file dianggap format/data rusak -> muat gagal dengan nomor baris, tanpa record parsial, data aktif tidak berubah.

## 3. Struktur data

### 3.1 `struct Candidate`
Menyimpan satu record UMKM (data sumber + turunan + skor).

| Field | Tipe (rencana) | Keterangan |
|---|---|---|
| `id` | `std::string` | ID unik, mis. UMKM001 |
| `namaUsaha` | `std::string` | Nama fiktif |
| `jumlahPenjualan` | `double` | M1, unit/periode |
| `pertumbuhanPenjualan` | `double` | M1, % (boleh negatif) |
| `frekuensiTransaksi` | `double`/`int` | M1, transaksi/periode |
| `pendapatan` | `double` | M2 sumber, Rp/periode |
| `totalBiaya` | `double` | M2 sumber, Rp/periode |
| `keuntunganBersih` | `double` | M2 turunan: `pendapatan - totalBiaya` |
| `efisiensiBiaya` | `double` | M2 turunan: `keuntunganBersih/totalBiaya*100` |
| `marginKeuntungan` | `double` | M2 turunan: `keuntunganBersih/pendapatan*100` |
| `status` | `std::string`/enum | `VALID`, `DATA_INCOMPLETE`, `INVALID` |
| `catatanStatus` | `std::string` | Alasan status |
| `skorM1`, `skorM2`, `skorAkhir` | `double` | Hasil perhitungan (hanya bermakna bila VALID) |

Catatan: tipe final dapat disesuaikan saat implementasi; makna field tetap. Field turunan dihitung dari sumber, bukan acak terpisah.

### 3.2 `struct Node` (Singly Linked List manual)
```text
struct Node {
    Candidate data;
    Node* next;
};
```
- `head` (tipe `Node*`) menunjuk ke node pertama; list kosong jika `head == nullptr`.
- Tidak ada `prev` (singly linked list).
- Traversal: mulai dari `head`, ikuti `next` sampai `nullptr`.

### 3.3 Pointer & linked list (penggunaan bermakna)
- **Pointer node:** `Node* head`, `Node* current`, `Node* prev` (variabel bantu lokal saat delete/traversal; bukan field doubly list) digunakan untuk navigasi.
- **Alokasi dinamis:** node baru dibuat dengan `new Node`; node yang dihapus dibebaskan dengan `delete` (mencegah leak).
- **CRUD:**
  - Tambah: buat `Node` baru, set `next = nullptr`, sambungkan ke tail (O(1) jika simpan pointer tail; O(n) jika traversal).
  - Ubah: cari node (linear search), akses `current->data` lewat pointer, perbarui field.
  - Hapus: cari node target dengan pointer `current` dan penunjuk `prevNode`; sambungkan `prevNode->next = current->next` (atau pindah `head`), lalu `delete current`.
  - Tampil: traversal dari `head`.
- **Passing pointer/reference:** fungsi dapat menerima `Node*`/`Node*&` (untuk ubah head) atau `Candidate*`/`Candidate&` untuk operasi tanpa salin berlebihan.
- **Swap saat sort:** swap isi `Candidate` (data) antar node, atau swap pointer sesuai desain; harus aman dan terdokumentasi.

### 3.4 Stack LIFO manual (riwayat aksi) — implementasi tahap 09
```text
const int MAX_STACK = 100;

enum class ActionType { ADD, EDIT, DELETE };

struct HistoryAction {
    ActionType jenis;   // ADD | EDIT | DELETE
    Candidate sebelum;  // snapshot sebelum (dipakai EDIT/DELETE)
    Candidate sesudah;  // snapshot sesudah (dipakai ADD/EDIT)
    int posisi;         // indeks node (0-based) saat aksi
};

struct HistoryStack {
    HistoryAction data[MAX_STACK]; // array manual
    int top; // -1 jika kosong
};
```
- `initStack`, `isEmpty`, `isFull`, `push`, `pop`, `peek`, `size` (`stackSize`), `displayHistory` (tampil dari atas ke bawah/LIFO).
- `push` saat penuh: **ditolak** dengan pesan jelas (aksi CRUD yang sudah berhasil tetap berhasil, tapi tidak dicatat). `pop/peek` saat kosong: pesan jelas.
- **Undo (pop lalu balik aksi):**
  - `ADD`: hapus record yang ditambahkan (berdasarkan ID snapshot sesudah).
  - `EDIT`: kembalikan field record ke snapshot `sebelum` (`validateAndDerive` dipanggil ulang).
  - `DELETE`: sisipkan kembali snapshot `sebelum` pada `posisi` semula; jika posisi > panjang list, sisip di akhir.
- Stack **dikosongkan (`initStack`) setiap muat CSV yang sukses** (replace-after-success); muat gagal tidak mengubah stack/data aktif.
- Implementasi manual di `src/history_stack.h/.cpp` (bukan `std::stack`/`std::vector` sebagai stack).

## 4. Menu aplikasi (rencana)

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
```

Catatan: urutan/label menu dapat disesuaikan saat implementasi, tetapi fungsi inti (muat/fallback, muat ulang sumber, CRUD, cari, hitung, ranking, stack, simpan/muat) wajib ada. Status tahap 09: menu 10 (Riwayat) dan 11 (Undo) sudah berperilaku nyata (stack LIFO manual).

## 5. Validasi & error handling

| Kasus | Penanganan |
|---|---|
| File CSV tidak ditemukan | Coba fallback sesuai aturan. Jika keduanya tidak ada: tampilkan pesan error, jangan crash; tawarkan kembali ke menu. |
| Baris CSV format rusak (jumlah kolom salah / teks pada kolom angka / nilai non-finite `nan`/`inf` / overflow numerik / ID kosong / ID duplikat dalam file / seed tidak valid) | Muat **gagal** dengan laporan nomor baris; tidak ada record parsial; data aktif tidak berubah (muat transaksional ke struktur sementara, baru ganti jika semua baris valid format). |
| Record berformat benar tapi bernilai tidak sah | Record tetap dimuat ke list dengan status `INVALID` atau `DATA_INCOMPLETE` (sesuai kasus) + catatan; bukan kegagalan muat. |
| Field wajib kosong | Set `DATA_INCOMPLETE`, catatan field mana kosong. |
| Nilai non-numerik / non-finite (`nan`,`inf`) / overflow pada field numerik | **Muat CSV:** format rusak -> muat gagal dengan laporan nomor baris, tanpa record parsial, data aktif tidak berubah. **Input manual:** tolak/minta ulang (tidak disimpan sebagai record); guard `isfinite` di validasi menandai INVALID jika lolos input. |
| `namaUsaha` mengandung koma/kutip/newline | **INVALID** dengan catatan (pengganti sementara sebelum escaping CSV di tahap 09) agar Simpan lalu Muat tidak merusak struktur kolom. |
| `totalBiaya == 0` | `INVALID`, catatan "totalBiaya nol: efisiensiBiaya tidak terdefinisi". |
| `pendapatan == 0` | `INVALID`, catatan "pendapatan nol: marginKeuntungan tidak terdefinisi". |
| `pendapatan < 0` atau `totalBiaya < 0` | `INVALID`, catatan "pendapatan/totalBiaya negatif tidak valid". |
| `frekuensiTransaksi < 0` atau `jumlahPenjualan < 0` | `INVALID`. |
| Pertumbuhan negatif / keuntungan negatif | VALID (bermakna domain) jika field lengkap dan penyebut valid. |
| `max == min` pada indikator | Skor indikator = 50 untuk semua record VALID pada indikator itu; tampilkan penjelasan. |
| Input menu bukan angka/di luar rentang | Pesan error, minta input ulang. |
| ID duplikat saat tambah | Tolak dengan pesan jelas. |
| Hapus/cari ID tidak ditemukan | Pesan "data tidak ditemukan". |
| Stack kosong saat pop/undo | Pesan "riwayat kosong". |
| Stack penuh saat push | Pesan "riwayat penuh" (aksi CRUD dibatalkan atau tetap dilakukan tanpa bisa di-undo; keputusan final didokumentasikan saat implementasi; default aman: batalkan aksi yang butuh undo). |
| List kosong saat tampil/ranking | Pesan "data kosong". |
| Pembagian nol umum | Selalu dicek sebelum operasi bagi. |
| Menu Muat / Muat ulang | Kosongkan/free list aktif lama lebih dulu, lalu ganti dengan list hasil muat. Pengosongan dilakukan setelah muat sementara terbukti sukses (pola replace-after-success) sehingga data aktif tidak berubah saat muat gagal. **Setelah list aktif berhasil diganti, stack riwayat dikosongkan (`initStack`)** karena snapshot undo mengacu ke data lama. Muat gagal: stack/data aktif tidak diubah. |
| Simpan CSV | Tulis atomik ke `<path>.tmp` lalu `rename` ke tujuan. Gagal buka/tulis/flush/close/rename => return false + pesan; file tujuan lama tetap utuh; `.tmp` dibersihkan. |

## 6. Aturan ranking
- Hanya record `VALID` yang dihitung skor dan masuk ranking.
- `showRanking()` **wajib memanggil `computeAllScores()` terlebih dahulu** agar skor terbaru sebelum pengurutan.
- Urutkan dengan **Selection Sort manual** (bukan `std::sort`).
- Kunci urut (tie-break):
  1. `skorAkhir` (S) **menurun** (desc)
  2. jika sama (selisih absolut <= `1e-9`): `skorM1` **menurun** (desc)
  3. jika masih sama (selisih absolut <= `1e-9`): `id` **menaik** (asc, leksikografis/nominal konsisten)
- Perbandingan skor desimal menggunakan toleransi `EPS = 1e-9` untuk menghindari artefak floating-point.
- Tampilkan peringkat, ID, nama, M1, M2, S (2 desimal), status.
- Record non-VALID dapat ditampilkan di bagian terpisah "tidak masuk ranking" dengan alasan.

## 7. Pseudocode

### 7.1 Alur utama
```text
// Implementasi nyata tahap 08/09 (menu + stack riwayat/undo + file handling).
FUNCTION main():
    head <- NULL; tail <- NULL
    initStack(history)
    CALL loadDataAuto(head, tail, history)    // prioritas umkm_saved.csv, fallback dataset_synthetic.csv
    CALL runMenu(head, tail, history)
    CALL clearList(head, tail)
END FUNCTION

FUNCTION runMenu(head, tail, history):
    loop <- true
    WHILE loop = true DO
        CALL showMenu()
        choice <- readMenuChoice(stdin, 0, 12, choice)  // aman: non-angka/kosong/rentang/EOF
        IF EOF THEN print "EOF terdeteksi. Keluar dari menu."; BREAK
        IF pilihan tidak valid THEN print "Pilihan tidak valid. Masukkan angka 0..12."; CONTINUE
        SWITCH choice
            CASE 1: CALL loadDataAuto(head, tail, history)        // replace-after-success; initStack bila sukses
            CASE 2: CALL loadDataFromPath(head, tail, history, "data/dataset_synthetic.csv")
            CASE 3: IF head = NULL THEN print "Data kosong." ELSE CALL displayList(head)
            CASE 4: baca field; insertNode(); JIKA sukses: push(ADD, sesudah, posisi)
            CASE 5: cari ID; baca field; updateNodeById(); JIKA sukses: push(EDIT, sebelum, sesudah, posisi)
            CASE 6: cari ID; simpan snapshot+posisi; deleteNodeById(); JIKA sukses: push(DELETE, sebelum, posisi)
            CASE 7: CALL linearSearchById() / linearSearchByNama()
            CASE 8: CALL computeAllScores(head, note) + tampil tabel M1/M2/S
            CASE 9: CALL showRanking(head)
            CASE 10: CALL displayHistory(history)   // LIFO, terbaru dulu
            CASE 11: pop(history) -> undoAction()    // ADD:hapus; EDIT:restore sebelum; DELETE:sisip posisi
            CASE 12: CALL saveCsv(head, "data/umkm_saved.csv") // atomik .tmp -> rename
            CASE 0: print "Keluar dari aplikasi."; loop <- false
        END SWITCH
    END WHILE
END FUNCTION
```

### 7.2 Muat data (fallback + transaksional)
```text
FUNCTION loadDataAuto(headRef, stackRef):
    IF fileExists("data/umkm_saved.csv") THEN
        CALL loadCsvTransactional(headRef, stackRef, "data/umkm_saved.csv")
    ELSE
        CALL loadCsvTransactional(headRef, stackRef, "data/dataset_synthetic.csv")
    END IF
END FUNCTION

FUNCTION loadCsvTransactional(headRef, stackRef, path):
    tempHead <- NULL
    tempTail <- NULL
    lineNo <- 0
    open file path
    IF open fails THEN print "Gagal buka file"; RETURN
    WHILE read line DO
        lineNo <- lineNo + 1
        IF header line THEN CONTINUE
        parsed <- parseCsvLine(line, lineNo)
        IF parsed.formatError THEN
            print "Muat gagal: format rusak pada baris " + lineNo
            freeList(tempHead)
            close file
            RETURN   // data aktif tidak berubah
        END IF
        rec <- validateAndDerive(parsed.candidate)
        appendNode(tempHead, tempTail, rec)  // O(1) dengan tail
    END WHILE
    close file
    freeList(headRef)        // kosongkan list lama setelah muat sementara sukses
    headRef <- tempHead
    initStack(stackRef)      // kosongkan riwayat undo karena data aktif sudah diganti
    print "Muat berhasil"
END FUNCTION
```

### 7.3 Validasi & hitung turunan M2
```text
FUNCTION validateAndDerive(c: Candidate) RETURNS Candidate:
    c.status <- "VALID"
    c.catatanStatus <- ""
    IF anyRequiredFieldEmpty(c) THEN
        c.status <- "DATA_INCOMPLETE"; c.catatanStatus <- "field kosong"; RETURN c
    END IF
    IF c.jumlahPenjualan < 0 OR c.frekuensiTransaksi < 0 THEN
        c.status <- "INVALID"; c.catatanStatus <- "nilai penjualan/frekuensi negatif"; RETURN c
    END IF
    IF c.pendapatan < 0 OR c.totalBiaya < 0 THEN
        c.status <- "INVALID"; c.catatanStatus <- "pendapatan/totalBiaya negatif"; RETURN c
    END IF
    IF c.totalBiaya == 0 THEN
        c.status <- "INVALID"; c.catatanStatus <- "totalBiaya nol"; RETURN c
    END IF
    IF c.pendapatan == 0 THEN
        c.status <- "INVALID"; c.catatanStatus <- "pendapatan nol"; RETURN c
    END IF
    c.keuntunganBersih <- c.pendapatan - c.totalBiaya
    c.efisiensiBiaya <- (c.keuntunganBersih / c.totalBiaya) * 100
    c.marginKeuntungan <- (c.keuntunganBersih / c.pendapatan) * 100
    RETURN c
END FUNCTION
```

### 7.4 Hitung skor (min-max BENEFIT)
Implementasi tahap 06/07/08: `normalizeBenefit()` berada di `src/scoring.h`/`src/scoring.cpp` (dipakai bersama M1 dan M2, tanda tangan sama). `computeM1Scores()` ada di `src/m1.*`, `computeM2Scores()` di `src/m2.*` (memakai field turunan hasil `validateAndDerive`, bukan menghitung ulang). Keduanya mengisi skor hanya pada record VALID. Sejak tahap 08, `computeAllScores()` di `src/ranking.cpp` memanggil kedua modul itu lalu mengisi `skorAkhir = 0.50*M1 + 0.50*M2` untuk record VALID (satu traversal pointer); `note` berisi jumlah record VALID atau "Tidak ada record VALID". Rincian: `docs/m1_method.md`, `docs/m2_method.md`.
```text
FUNCTION normalizeBenefit(x, minVal, maxVal) RETURNS double:
    IF maxVal == minVal THEN RETURN 50.0
    RETURN 100.0 * (x - minVal) / (maxVal - minVal)
END FUNCTION

FUNCTION computeAllScores(head, note):
    CALL computeM1Scores(head)   // src/m1.cpp: min/max VALID -> skorM1
    CALL computeM2Scores(head)   // src/m2.cpp: field turunan VALID -> skorM2
    n <- 0
    current <- head
    WHILE current != NULL DO
        IF current.data.status == "VALID" THEN
            current.data.skorAkhir <- 0.50*current.data.skorM1 + 0.50*current.data.skorM2
            n <- n + 1
        END IF
        current <- current.next
    END WHILE
    IF n = 0 THEN note <- "Tidak ada record VALID"
    ELSE note <- "Skor dihitung untuk " + n + " record VALID"
END FUNCTION
```

### 7.5 Ranking (compute -> build -> selection sort)
Rantai call stack (nyata, sesuai kode): `main() -> runMenu() -> showRanking() -> buildRanking() -> computeAllScores()`.
Catatan: sejak tahap 08 `computeAllScores()` menghitung M1/M2/S nyata; `buildRanking()` juga memanggil `selectionSortRanking()`. Tampilan ranking memuat kolom `Status` dan daftar record non-VALID dengan `catatanStatus` di bawah tabel.
```text
FUNCTION showRanking(head):
    note <- ""
    ranked <- buildRanking(head, note)   // runMenu -> showRanking -> buildRanking
    print note
    IF head = NULL THEN print "Data kosong."; RETURN
    IF ranked kosong THEN print "Tidak ada record VALID untuk ranking"
    ELSE display ranking table (rank: ID, Nama, M1, M2, S, Status; 2 desimal)
    // lanjut: tampilkan record DATA_INCOMPLETE/INVALID + alasan (tidak masuk ranking)
END FUNCTION

FUNCTION buildRanking(head, note) RETURNS array:
    CALL computeAllScores(head, note)    // buildRanking -> computeAllScores (nyata tahap 08)
    arr <- collect VALID records from head
    CALL selectionSortRanking(arr)       // buildRanking -> selectionSortRanking
    RETURN arr
END FUNCTION

FUNCTION selectionSortRanking(arr, n):
    FOR i <- 0 TO n-2 DO
        best <- i
        FOR j <- i+1 TO n-1 DO
            IF isBetter(arr[j], arr[best]) THEN best <- j
        END FOR
        IF best != i THEN swap(arr[i], arr[best])
    END FOR
END FUNCTION

FUNCTION isBetter(a, b) RETURNS bool:
    EPS <- 1e-9
    IF abs(a.skorAkhir - b.skorAkhir) > EPS THEN RETURN a.skorAkhir > b.skorAkhir
    IF abs(a.skorM1 - b.skorM1) > EPS THEN RETURN a.skorM1 > b.skorM1
    RETURN a.id < b.id
END FUNCTION
```

### 7.6 Linear Search
```text
FUNCTION linearSearchById(head, key) RETURNS Node*:
    current <- head
    WHILE current != NULL DO
        IF current.data.id == key THEN RETURN current
        current <- current.next
    END WHILE
    RETURN NULL
END FUNCTION
```

### 7.7 Stack LIFO
```text
FUNCTION push(stack, action) RETURNS bool:
    IF stack.top >= MAX_STACK-1 THEN RETURN false
    stack.top <- stack.top + 1
    stack.items[stack.top] <- action
    RETURN true
END FUNCTION

FUNCTION pop(stack, outAction) RETURNS bool:
    IF stack.top < 0 THEN RETURN false
    outAction <- stack.items[stack.top]
    stack.top <- stack.top - 1
    RETURN true
END FUNCTION
```

### 7.8 Simpan CSV
```text
FUNCTION saveData(head, path="data/umkm_saved.csv"):
    open file path for write
    IF open fails THEN print "Gagal menyimpan"; RETURN
    write header
    current <- head
    WHILE current != NULL DO
        write current.data as CSV row
        current <- current.next
    END WHILE
    close file
    print "Data disimpan ke " + path
END FUNCTION
```

## 8. Flowchart (Mermaid)

### 8.1 Alur utama aplikasi
```mermaid
flowchart TD
    A([Mulai]) --> B["Init head=NULL, stack kosong"]
    B --> C{"umkm_saved.csv ada?"}
    C -- Ya --> D["Muat data/umkm_saved.csv (transaksional)"]
    C -- Tidak --> E["Muat data/dataset_synthetic.csv (transaksional)"]
    D --> F["Tampilkan menu"]
    E --> F
    F --> G[/Input pilihan/]
    G --> H{"Pilihan"}
    H -- "1 Muat (prioritas saved)" --> D2["Muat sesuai prioritas/fallback"] --> F
    H -- "2 Muat ulang sumber" --> D3["Muat data/dataset_synthetic.csv"] --> F
    H -- "3 Tampil" --> I["Traversal linked list tampil semua"] --> F
    H -- "4 Tambah" --> J["Input data -> validasi/derive -> append node -> push stack"] --> F
    H -- "5 Ubah" --> K["Cari ID -> update via pointer -> push stack"] --> F
    H -- "6 Hapus" --> L["Cari ID -> unlink node -> delete -> push stack"] --> F
    H -- "7 Cari" --> M["Linear search ID/nama -> tampil hasil"] --> F
    H -- "8 Hitung skor" --> N["computeAllScores(head)"] --> F
    H -- "9 Ranking" --> O["showRanking(head)"] --> F
    H -- "10 Riwayat" --> P["Tampil stack"] --> F
    H -- "11 Undo" --> Q["Pop stack -> rollback aksi"] --> F
    H -- "12 Simpan" --> R["Tulis ke data/umkm_saved.csv"] --> F
    H -- "0 Keluar" --> S["Free list & cleanup"]
    H -- lain --> T["Pesan pilihan tidak valid"] --> F
    S --> U([Selesai])
```

### 8.2 Input & validasi record
```mermaid
flowchart TD
    A([Input/Load record]) --> B{"Field wajib lengkap?"}
    B -- Tidak --> C["Set DATA_INCOMPLETE + catatan"]
    B -- Ya --> D{"Format numerik valid?"}
    D -- Tidak --> E["Muat CSV: gagal + nomor baris; Input manual: tolak/minta ulang"]
    D -- Ya --> F{"jumlahPenjualan < 0 atau frekuensiTransaksi < 0?"}
    F -- Ya --> G["Set INVALID + catatan"]
    F -- Tidak --> H{"pendapatan < 0 atau totalBiaya < 0?"}
    H -- Ya --> I["Set INVALID: pendapatan/totalBiaya negatif"]
    H -- Tidak --> J{"totalBiaya == 0?"}
    J -- Ya --> K["Set INVALID: totalBiaya nol"]
    J -- Tidak --> L{"pendapatan == 0?"}
    L -- Ya --> M["Set INVALID: pendapatan nol"]
    L -- Tidak --> N["Hitung keuntunganBersih = pendapatan-totalBiaya"]
    N --> O["Hitung efisiensiBiaya = keuntunganBersih/totalBiaya*100"]
    O --> P["Hitung marginKeuntungan = keuntunganBersih/pendapatan*100"]
    P --> Q["Set VALID"]
    C --> Z([Selesai validasi])
    E --> Z
    G --> Z
    I --> Z
    K --> Z
    M --> Z
    Q --> Z
```

### 8.3 Hitung skor (M1/M2/S)
```mermaid
flowchart TD
    A([Mulai hitung skor]) --> B["Traversal list: kumpulkan min/max per indikator dari VALID"]
    B --> C{"Ada record VALID?"}
    C -- Tidak --> D["Tampilkan pesan: tidak ada data VALID"] --> Z([Selesai])
    C -- Ya --> E["Set current = head"]
    E --> F{"current != NULL?"}
    F -- Tidak --> Y["Tampilkan tabel skor 2 desimal"] --> Z
    F -- Ya --> G{"current.data VALID?"}
    G -- Tidak --> H["current = current.next"] --> F
    G -- Ya --> I["Normalisasi 6 indikator BENEFIT"]
    I --> J{"max == min indikator?"}
    J -- Ya --> K["skor indikator = 50"]
    J -- Tidak --> L["skor = 100*(x-min)/(max-min)"]
    K --> M["Hitung M1 = 0.50*sJual + 0.30*sTumbuh + 0.20*sFreq"]
    L --> M
    M --> N["Hitung M2 = 0.50*sUntung + 0.30*sEf + 0.20*sMargin"]
    N --> O["Hitung S = 0.50*M1 + 0.50*M2"]
    O --> H
```

### 8.4 Sorting / ranking (Selection Sort)
```mermaid
flowchart TD
    A([Mulai showRanking]) --> A1["CALL buildRanking(head, note)"]
    A1 --> A2["buildRanking: CALL computeAllScores(head, note) (stub tahap 05)"]
    A2 --> B["Kumpulkan record VALID ke array/list tampilan"]
    B --> C{"n > 0?"}
    C -- Tidak --> D["Tampilkan: tidak ada record VALID untuk ranking"] --> Z([Selesai])
    C -- Ya --> S["CALL selectionSortRanking(arr)"]
    S --> E["i = 0"]
    E --> F{"i < n-1?"}
    F -- Tidak --> P["Tampilkan ranking 1..n"] --> Z
    F -- Ya --> G["best = i; j = i+1"]
    G --> H{"j < n?"}
    H -- Tidak --> L{"best != i?"}
    H -- Ya --> I{"arr[j] lebih baik dari arr[best]? (S desc, tie M1 desc, tie ID asc; EPS=1e-9)"}
    I -- Ya --> J["best = j"] --> K["j = j+1"]
    I -- Tidak --> K
    K --> H
    L -- Ya --> M["swap arr[i] dan arr[best]"] --> N["i = i+1"]
    L -- Tidak --> N
    N --> F
```

Catatan "lebih baik": S desc; jika `abs(deltaS) <= 1e-9` maka M1 desc; jika `abs(deltaM1) <= 1e-9` maka ID asc.

### 8.5 Searching (Linear Search)
```mermaid
flowchart TD
    A([Mulai cari]) --> B[/Input kunci: ID atau Nama/]
    B --> C["current = head; found = NULL"]
    C --> D{"current != NULL?"}
    D -- Tidak --> E{"found NULL?"}
    D -- Ya --> F{"current.data cocok kunci?"}
    F -- Ya --> G["found = current; tampilkan data"] --> H{"mode cari semua/nama duplikat?"}
    F -- Tidak --> I["current = current.next"] --> D
    H -- Ya --> I
    H -- Tidak --> Z([Selesai])
    E -- Ya --> J["Tampilkan: data tidak ditemukan"] --> Z
    E -- Tidak --> Z
```

### 8.6 Penyimpanan (Simpan/Muat) — transaksional
```mermaid
flowchart TD
    A([Menu Simpan/Muat]) --> B{"Aksi?"}
    B -- Simpan --> C["Buka data/umkm_saved.csv untuk tulis"]
    C --> D{"File bisa dibuka?"}
    D -- Tidak --> E["Pesan error simpan"] --> Z([Selesai])
    D -- Ya --> F["Tulis header CSV"]
    F --> G["current = head"]
    G --> H{"current != NULL?"}
    H -- Ya --> I["Tulis baris CSV dari current.data"] --> J["current = current.next"] --> H
    H -- Tidak --> K["Tutup file; pesan sukses"] --> Z

    B -- Muat/MuatUlang --> L["Tentukan path (saved fallback/sumber)"]
    L --> M["Buka file; siapkan tempHead=NULL, tempTail=NULL, lineNo=0"]
    M --> N{"Baca baris berikutnya?"}
    N -- Tidak --> T["Tutup file; freeList(head lama); head=tempHead; initStack(stack); pesan sukses"] --> Z
    N -- Ya --> O["lineNo++ ; parse baris"]
    O --> P{"Format rusak? (kolom salah/teks di angka)"}
    P -- Ya --> Q["Lapor 'format rusak baris lineNo'; freeList(tempHead); tutup file; RETURN (data aktif tidak berubah)"] --> Z
    P -- Tidak --> R["validateAndDerive(record) -> status VALID/INVALID/DATA_INCOMPLETE"]
    R --> S["appendNode(tempHead,tempTail,record) O(1)"] --> N
```

## 9. Call Stack (wajib dapat dijelaskan)

Rantai pemanggilan utama untuk ranking (nyata, sesuai kode tahap 08 di `src/main.cpp`/`src/menu.cpp`):
```text
main()
  -> loadDataAuto(head, tail)            // replace-after-success
  -> runMenu(head, tail)
    -> showRanking(head)                 // pilihan menu 9
      -> buildRanking(head, note)
        -> computeAllScores(head, note)  // nyata: M1 + M2 + S
          -> computeM1Scores(head) -> normalizeBenefit()
          -> computeM2Scores(head) -> normalizeBenefit()
        -> selectionSortRanking(arr)
```
Catatan: `buildRanking()` juga memanggil `selectionSortRanking(arr)`. Modul M1 ada di `src/m1.*`, M2 di `src/m2.*`, normalisasi bersama di `src/scoring.*`. `S = 0.50*M1 + 0.50*M2` dihitung di `computeAllScores()` hanya untuk record VALID. Input menu aman ada di `src/menu.cpp` (`readMenuChoice`, `readDoubleValue`, `readIntValue`, `readNonEmptyLine`, `readRawLine`) dan diuji dengan `std::istringstream`.

Urutan masuk (push ke call stack): `main` masuk pertama, lalu memanggil `runMenu`; `runMenu` memanggil `showRanking`; `showRanking` memanggil `buildRanking`; `buildRanking` memanggil `computeAllScores` (dan setelah return memanggil `selectionSortRanking`).

Urutan keluar (pop dari call stack, LIFO): `computeAllScores` selesai dan kembali ke `buildRanking`; `buildRanking` selesai (setelah sort) dan kembali ke `showRanking`; `showRanking` kembali ke `runMenu`; `runMenu` kembali ke `main`.

Contoh lain: `main() -> runMenu() -> addRecord() -> validateAndDerive() -> push()` (stack aksi).

## 10. Analisis kompleksitas

Notasi: `n` = jumlah node/record dalam linked list (target 30), `m` = jumlah record VALID (m <= n), `k` = kapasitas stack (`MAX_STACK = 100`).

| Operasi | Struktur/Algoritma | Kompleksitas Waktu | Kompleksitas Ruang | Keterangan |
|---|---|---:|---:|---|
| Tampil semua data | Traversal singly linked list | O(n) | O(1) tambahan | Kunjungi tiap node sekali |
| Tambah record (append) | Append node | O(1) jika pakai pointer tail; O(n) jika traversal ke tail | O(1) per node baru | Implementasi dianjurkan simpan `tail` |
| Ubah record (setelah ditemukan) | Linear search + update | O(n) | O(1) | Dominan pada pencarian |
| Hapus record | Linear search + unlink | O(n) | O(1) | Pointer `prevNode` dan `current` |
| Cari by ID/Nama | Linear Search manual | O(n) | O(1) | Cek satu per satu sampai ketemu/akhir |
| Hitung min/max indikator | Traversal list | O(n) | O(1) | 1 pass (atau konstanta pass) |
| Hitung skor semua record | Traversal list | O(n) | O(1) | Per record operasi konstanta |
| Ranking | Selection Sort manual pada array VALID | O(m^2) | O(m) | Salin m record VALID ke array untuk sort; swap O(1) |
| Push stack | Akses indeks top | O(1) | O(1) | Array dengan indeks `top` |
| Pop/peek stack | Akses indeks top | O(1) | O(1) | Tanpa pergeseran elemen |
| Simpan CSV | Traversal list + tulis file | O(n) | O(1) tambahan | I/O per baris |
| Muat CSV (transaksional) | Baca baris + parse + append sementara | O(n) dengan pointer tail; O(n^2) jika append tanpa tail (traversal tiap insert) | O(n) | Bangun list sementara n node; replace list aktif hanya jika sukses |

Catatan:
- Selection Sort tetap O(n^2) pada best/average/worst case (jumlah perbandingan ~n(n-1)/2).
- Linear Search O(n) worst case (data di akhir/tidak ada), O(1) best case (data di awal).
- Operasi stack O(1) berlaku bila memakai indeks `top` (array) tanpa traversal.
- Dengan n=30, semua operasi sangat ringan; fokus penilaian pada kebenaran algoritma manual dan keterjelasan.

## 11. Rencana pengujian tahap desain (untuk tahap berikutnya)
- Validasi: record dengan field kosong -> `DATA_INCOMPLETE`.
- Validasi: `totalBiaya == 0` atau `pendapatan == 0` -> `INVALID`.
- Validasi: `pendapatan < 0` atau `totalBiaya < 0` -> `INVALID`.
- Muat CSV: baris format rusak (kolom kurang/teks di angka) -> muat gagal dengan nomor baris, tanpa record parsial, data aktif tidak berubah.
- Muat CSV: record berformat benar tapi nilai tidak sah -> dimuat sebagai `INVALID`/`DATA_INCOMPLETE`.
- Perhitungan: keuntungan/efisiensi/margin sesuai rumus; rugi/pertumbuhan negatif tetap dihitung.
- Normalisasi: indikator `max == min` -> skor 50.
- Ranking: `showRanking` memanggil `computeAllScores`; urut S desc, tie M1 desc, tie ID asc (toleransi 1e-9).
- File: simpan tidak menimpa `dataset_synthetic.csv`; muat fallback berjalan; muat ulang sumber berjalan.
- Struktur data: operasi CRUD tidak merusak rantai `next`; stack LIFO sesuai urutan; undo ADD/EDIT/DELETE sesuai snapshot.
