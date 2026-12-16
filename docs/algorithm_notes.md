# Catatan Algoritma — Tahap 05 (Sort, Search, Call Stack)

## Cakupan
- Implementasi manual: Selection Sort (`src/sort_search.cpp`) dan Linear Search (`src/sort_search.cpp`).
- Dilarang/tidak dipakai: `std::sort`, `std::find`, `std::list`, `std::stack`.
- Perhitungan M1/M2/S **belum diimplementasikan** (tahap 06–08). `computeAllScores()` adalah **stub** yang hanya memberi catatan dan tidak mengubah skor; tes tahap 05 mengisi `skorAkhir`/`skorM1`/`skorM2` secara manual pada `Candidate`.
- Formula/bobot (tetap, belum dihitung di sini): `S = 0.50*M1 + 0.50*M2`.

## 1) Selection Sort — ranking (manual)

### Tujuan & aturan urut
Mengurutkan array `std::vector<Candidate>` berisi record VALID berdasarkan:
1. `skorAkhir` menurun
2. jika selisih skorAkhir <= `RANK_EPS` (1e-9) dianggap sama -> `skorM1` menurun
3. jika selisih skorM1 <= `RANK_EPS` dianggap sama -> `id` menaik (asc)

Perbandingan memakai toleransi `RANK_EPS = 1e-9` (`src/sort_search.h`) agar tie floating-point stabil (sesuai `docs/design.md`).

### Pseudocode
```text
function isBetter(a, b):  // a lebih baik dari b?
  if |a.skorAkhir - b.skorAkhir| > EPS: return a.skorAkhir > b.skorAkhir
  if |a.skorM1 - b.skorM1| > EPS: return a.skorM1 > b.skorM1
  return a.id < b.id

function selectionSortRanking(arr):
  n = length(arr)
  for i from 0 to n-2:
    best = i
    for j from i+1 to n-1:
      if isBetter(arr[j], arr[best]): best = j
    if best != i: swap(arr[i], arr[best])
```

### Trace singkat (contoh tie-break)
Input (skor diisi manual):
`[ (A,S=80,M1=70), (B,S=80,M1=90), (C,S=95,M1=10), (D,S=80,M1=90,ID=UMKM001), (E,S=80+5e-10,M1=90) ]` (ID B=UMKM002, E=UMKM003, D=UMKM001)
- i=0: best=C (S tertinggi) -> swap -> `[C, B, A, D, E]`
- i=1: S~80 sama (E dalam EPS), M1 90 > 70; tie M1 -> ID asc => D(UMKM001) terbaik -> swap -> `[C, D, A, B, E]`
- i=2: di sisa, B/E (M1 90) lebih baik dari A (M1 70); B(UMKM002) < E(UMKM003) -> B -> `[C, D, B, A, E]`
- i=3: E (M1 90) lebih baik dari A -> swap -> `[C, D, B, E, A]`
Hasil: C, D(UMKM001), B(UMKM002), E(UMKM003, EPS), A (M1 lebih rendah). Sesuai tes `testSelectionSortTieBreak`.

### Kompleksitas
- Waktu: O(n^2) (dua loop bersarang; perbandingan ~ n*(n-1)/2), kasus terbaik/rata/terburuk sama.
- Ruang tambahan: O(1) (swap in-place pada array).

### Lokasi kode
- `src/sort_search.h`: `RANK_EPS`, deklarasi `isBetterRanking`, `selectionSortRanking`.
- `src/sort_search.cpp`: `scoreGreater/scoreEqual` (EPS), `isBetterRanking`, `selectionSortRanking`.

## 2) Linear Search — manual

### Tujuan
Mencari node pada singly linked list: (a) berdasarkan `id`, (b) berdasarkan `namaUsaha`.

### Pseudocode (by ID)
```text
function linearSearchById(head, id):
  cur = head
  while cur != NULL:
    if cur.data.id == id: return cur
    cur = cur.next
  return NULL
```
(Varian `byNama` sama, membandingkan `namaUsaha`.)

### Trace singkat
List: UMKM001(Bakso) -> UMKM002(Soto) -> UMKM003(Mie) -> NULL
- cari ID `UMKM002`: cek UMKM001 (beda) -> cek UMKM002 (cocok) -> return node UMKM002.
- cari ID `UMKM999`: cek semua sampai NULL -> return NULL.
- cari nama `Mie`: UMKM001 beda -> UMKM002 beda -> UMKM003 cocok -> return node UMKM003.

### Kompleksitas
- Waktu: O(n) (paling buruk/target tidak ada = n perbandingan; terbaik O(1) di head).
- Ruang tambahan: O(1).

### Catatan perilaku
- `linearSearchByNama` memakai pencocokan **persis** (`==`) dan **case-sensitive** (mis. `"Bakso"` != `"bakso"`).
- Pencarian mengembalikan node pertama yang cocok (traversal dari head).

### Lokasi kode
- `src/sort_search.h`: deklarasi `linearSearchById`, `linearSearchByNama`.
- `src/sort_search.cpp`: implementasi traversal pointer `while (cur != nullptr)`.

## 3) Call Stack nyata (runtime)

### Rantai wajib
`main()` -> `runMenu()` -> `showRanking()` -> `buildRanking()` -> `computeAllScores()`

Catatan: `buildRanking()` juga memanggil `collectValid()` dan `selectionSortRanking()`. `computeAllScores()` adalah **stub tahap 05** (tidak menghitung M1/M2; hanya mengisi `note`); perhitungan nyata ditunda ke tahap 06–08.

### Lokasi kode
- `tests/test_sort_search.cpp`: `main()` memanggil `testCallStackChain()` yang memanggil `runMenu(head)`.
- `src/ranking.cpp`: `runMenu()` -> `showRanking()`; `showRanking()` -> `buildRanking()`; `buildRanking()` -> `computeAllScores()` lalu `collectValid()` lalu `selectionSortRanking()`.
- `src/ranking.h`: deklarasi + komentar stub.

### Ilustrasi call stack (saat `computeAllScores` dieksekusi)
```text
(top)
computeAllScores(head, note)   // stub: set note, return
buildRanking(head, note)       // lanjut collectValid + selectionSortRanking setelah return
showRanking(head)              // cetak note + tabel
runMenu(head)                  // cetak header demo
main()                         // entry program (tes)
(bottom)
```
Urutan masuk: main -> runMenu -> showRanking -> buildRanking -> computeAllScores. Urutan keluar: computeAllScores -> buildRanking -> showRanking -> runMenu -> main. Ini call stack mesin nyata (pemanggilan fungsi bersarang), bukan struktur data tiruan.

### Bukti eksekusi aktual
`./test_sort_search` (2026-12-16, build dengan `-fsanitize=address,undefined`): mencetak header demo, note stub "computeAllScores: STUB...", tabel ranking terurut, lalu `ALL TESTS PASSED` (EXIT:0).

## Catatan tambahan
- Perbandingan skor memakai `RANK_EPS = 1e-9`. Perbandingan berbasis epsilon **tidak transitif secara sempurna** (kasus batas teoretis), namun untuk 30 data dan skor yang dipakai di proyek ini efeknya dapat diabaikan; tie-break ID membuat hasil deterministik.

## 4) Kasus uji tahap 05 (aktual)
- Sort: data kosong, satu elemen, urutan terbalik, skor seri (tie-break M1 desc lalu ID asc) termasuk tie epsilon (<=1e-9).
- Search: list kosong, target ditemukan (by ID, by nama), target tidak ditemukan.
- Ranking: filter hanya VALID, urut benar, note stub ada; rantai call stack di-invoke lewat `runMenu()`.
- Mekanisme: makro `CHECK` (tidak memakai `assert`/NDEBUG), ASan+UBSan aktif. Semua PASS (lihat `PROGRESS.md`).
