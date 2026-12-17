# Laporan Pengujian — K13 Pengelolaan Kinerja UMKM

## Ruang lingkup
- Tahap 10: perbaikan presisi simpan + pengujian fungsional/algoritma.
- Lingkungan: Linux (Codespaces), `g++` C++17, flag `-Wall -Wextra -pedantic -g -fsanitize=address,undefined`.
- Formula/bobot: M1 50/30/20, M2 50/30/20, `S = 0.50*M1 + 0.50*M2` (tidak diubah).
- Tidak memakai `std::sort`/`std::find`/`std::list`/`std::stack`.

## Perubahan tahap 10 (presisi)
- `src/umkm.cpp` (`candidateToCsvRow`): penyimpanan numerik memakai `std::setprecision(15)` dengan `std::defaultfloat` (bukan fixed 2 desimal) agar round-trip tidak membulatkan nilai presisi internal. Tampilan skor tetap 2 desimal (formatting output, bukan penyimpanan).
- `tests/test_stack.cpp`: ditambah tes `testRoundTripPreciseValues()` — record dengan `jumlahPenjualan=1234.5678`, `pertumbuhanPenjualan=12.3456`, `pendapatan=1000.555`, `totalBiaya=333.3333` (+ pembanding) disimpan lalu dimuat; semua field sumber/turunan dan skor M1/M2/S identik (toleransi 1e-9).
- `data/dataset_synthetic.csv`: tidak diubah.
- Fixture baru: `data/test_fixtures/mixed_valid_incomplete_invalid.csv` (campuran VALID, DATA_INCOMPLETE field kosong, INVALID negatif/biaya nol/pendapatan nol; format CSV benar sehingga termuat sukses).

## Tes baru
- `tests/test_validation.cpp` (makro `CHECK`): validasi ID kosong/terlarang, nama kosong/berkoma, non-finite (nan/inf), nilai negatif, totalBiaya nol, pendapatan nol, pertumbuhan negatif tetap VALID; batas (0 penjualan, 0 frekuensi, rugi VALID); satu record VALID => skor 50; semua record non-VALID => ranking kosong; list kosong; min==max => skor 50; dataset 30 record dihitung ulang independen (toleransi 1e-9); fixture malformed gagal + nomor baris + tanpa parsial; fixture campuran termuat dengan status benar.

## Tabel kasus uji

| ID | Tujuan | Input | Hasil diharapkan | Hasil aktual | Status |
|---|---|---|---|---|---|
| V-01 | ID kosong/terlarang ditolak | ID "", "U 1", "U,1", "U\"1" | DATA_INCOMPLETE/INVALID sesuai aturan | Sesuai | PASS |
| V-02 | Nama kosong/berkoma ditolak | nama "", "Warung, A" | DATA_INCOMPLETE / INVALID | Sesuai | PASS |
| V-03 | Non-finite ditolak | NaN/Inf/-Inf pada field numerik | INVALID | Sesuai | PASS |
| V-04 | Nilai negatif domain tidak sah | jual/freq/pendapatan/biaya negatif | INVALID | Sesuai | PASS |
| V-05 | Pembagi nol ditolak | totalBiaya 0, pendapatan 0 | INVALID + catatan | Sesuai | PASS |
| V-06 | Pertumbuhan negatif tetap VALID | pertumbuhan -25.5 | VALID, nilai terjaga | Sesuai | PASS |
| V-07 | Batas bawah nol | jual=0, freq=0, tumbuh=0 | VALID | Sesuai | PASS |
| V-08 | Rugi tetap VALID | pendapatan < totalBiaya | VALID, turunan negatif | Sesuai | PASS |
| V-09 | Satu record VALID | 1 VALID di list | M1/M2/S = 50 | Sesuai | PASS |
| V-10 | Semua non-VALID | DATA_INCOMPLETE + INVALID saja | ranking kosong, note "Tidak ada record VALID" | Sesuai | PASS |
| V-11 | List kosong | head nullptr | computeAllScores aman, ranking kosong, search nullptr | Sesuai | PASS |
| V-12 | min==max per indikator | 2 record nilai identik | semua skor 50 | Sesuai | PASS |
| V-13 | Dataset 30 hitung ulang independen | `data/dataset_synthetic.csv` | M1/M2/S cocok rumus manual (1e-9), 30 VALID | Sesuai | PASS |
| V-14 | Malformed CSV ditolak transaksional | fixture bad_number/columns/nan/inf/overflow/bad_id | gagal, errorLine>0, no partial | Sesuai | PASS |
| V-15 | Fixture campuran dimuat | mixed_valid_incomplete_invalid.csv | 1 VALID, 2 DATA_INCOMPLETE, 6 INVALID | Sesuai | PASS |
| S-01 | Stack kosong pop/peek | stack baru | false + pesan | Sesuai | PASS |
| S-02 | LIFO push/pop/peek | 3 aksi | urutan DELETE,EDIT,ADD | Sesuai | PASS |
| S-03 | Stack penuh | 101 push | push ke-101 ditolak, isi utuh | Sesuai | PASS |
| S-04 | Undo ADD/EDIT/DELETE | snapshot sebelum/sesudah | list kembali persis | Sesuai | PASS |
| S-05 | Undo berurutan | ADD,EDIT,DELETE lalu undo 3x | state awal identik | Sesuai | PASS |
| S-06 | Stack dibersihkan saat muat sukses saja | muat gagal lalu sukses | gagal: stack/data utuh; sukses: stack kosong, data ganti | Sesuai | PASS |
| S-07 | saveCsv atomik gagal tulis | path tak bisa ditulis / rename gagal | return false, pesan, file lama utuh, .tmp bersih | Sesuai | PASS |
| S-08 | Round-trip identik | 30 record + INVALID + DATA_INCOMPLETE | semua field identik setelah save->load | Sesuai | PASS |
| S-09 | Round-trip presisi nilai + skor | 1234.5678/12.3456/1000.555/333.3333 | nilai & skor identik (1e-9) | Sesuai | PASS |
| I-01 | Integrasi ranking dataset 30 | dataset_synthetic.csv | rank 1 UMKM002, terakhir UMKM001, tie 003<004, S=0.5*M1+0.5*M2 | Sesuai | PASS |
| I-02 | Non-VALID tidak mempengaruhi skor | tambah INC/INV ekstrem | skor VALID tetap identik | Sesuai | PASS |
| I-03 | Input aman | non-angka/kosong/out-of-range/EOF | status INVALID/EOF_REACHED/OK sesuai | Sesuai | PASS |
| M1-01..07 | M1 normalisasi/bobot/kasus/batas/dataset | (lihat test_m1.cpp) | semua sesuai | Sesuai | PASS |
| M2-01..07 | M2 normalisasi/bobot/kasus/rugi/dataset | (lihat test_m2.cpp) | semua sesuai | Sesuai | PASS |
| L-01..13 | Linked list + CSV + CRUD | (lihat test_linked_list.cpp) | semua sesuai | Sesuai | PASS |
| SS-01..08 | Sort/search/tie-break/call stack | (lihat test_sort_search.cpp) | semua sesuai | Sesuai | PASS |
| E2E-01 | Menu end-to-end | input terpipa (CRUD+riwayat+undo+simpan+muat+input buruk+EOF) | semua langkah PASS, exit 0, tidak ada artefak | Sesuai | PASS |

## Perintah build & run (dari root repo)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_validation.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp src/history_stack.cpp -o test_validation && ./test_validation
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_stack && ./test_stack
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_integration.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_integration && ./test_integration
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1 && ./test_m1
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2 && ./test_m2
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o test_sort_search && ./test_sort_search
bash tests/e2e_menu.sh
```

## Output asli

```text
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_validation.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp src/history_stack.cpp -o test_validation
===== EXIT:0
===== CMD: ./test_validation
[CASE] aturan validasi dasar done
[CASE] batas (0 penjualan/frekuensi, rugi valid) done
[CASE] satu record VALID => semua skor 50 done
[CASE] semua record non-VALID => ranking kosong done
[CASE] list kosong untuk ranking/skor done
[CASE] min==max => skor 50 untuk semua record pada indikator done
[CASE] dataset 30 record dihitung ulang independen done
[CASE] malformed fixtures gagal + line number + no partial done
[CASE] fixture campuran VALID/DATA_INCOMPLETE/INVALID dimuat done
ALL TESTS PASSED
===== EXIT:0
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_stack
tests/test_stack.cpp: In function ‘void testRoundTripPreciseValues()’:
tests/test_stack.cpp:489:5: error: ‘computeAllScores’ was not declared in this scope
  489 |     computeAllScores(head, note);
      |     ^~~~~~~~~~~~~~~~
===== EXIT:1
===== CMD: ./test_stack
environment: line 1: ./test_stack: No such file or directory
===== EXIT:127
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_integration.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_integration
===== EXIT:0
===== CMD: ./test_integration
[CASE] ranking dataset 30 record + urutan + S done
[CASE] non-VALID excluded + min/max unchanged done
[CASE] safe input (non-angka, kosong, rentang, EOF) done
ALL TESTS PASSED
===== EXIT:0
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1
===== EXIT:0
===== CMD: ./test_m1
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M1 total 100% done
[CASE] manual 4-record example + non-VALID unaffected done
[CASE] single VALID (all max==min) => M1 50 done
[CASE] negative growth + per-indicator max==min done
[CASE] no VALID records leaves data unchanged done
[CASE] dataset 30 record: skorM1 0..100 + ekstrem wajar done
ALL TESTS PASSED
===== EXIT:0
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2
===== EXIT:0
===== CMD: ./test_m2
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M2 total 100% done
[CASE] manual 4-record example done
[CASE] rugi/negatif VALID + skor benar done
[CASE] INVALID/DATA_INCOMPLETE diabaikan + tidak diubah done
[CASE] satu VALID => 50; tanpa VALID tidak mengubah done
[CASE] dataset 30 record: skorM2 0..100, hitung ulang, 8 rugi < untung terbaik done
ALL TESTS PASSED
===== EXIT:0
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list
===== EXIT:0
===== CMD: ./test_linked_list
[CASE] empty list done
[CASE] insert/find/update/duplicate done
[CASE] delete head/middle/tail done
[CASE] load 30-row dataset done
[CASE] fixture invalid values done
[CASE] malformed csv no partial load done
[CASE] duplicate id fails transactional done
[CASE] missing file handled done
[CASE] nan/inf/overflow rejected done
[CASE] bad ID rejected done
[CASE] id spaces rejected + roundtrip exact done
[CASE] comma-name rejected + non-finite guard done
[CASE] save/load roundtrip done
ALL TESTS PASSED
===== EXIT:0
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o test_sort_search
===== EXIT:0
===== CMD: ./test_sort_search
[CASE] sort empty done
[CASE] sort one element done
[CASE] sort reverse order done
[CASE] sort tie-break (M1 desc, ID asc, EPS) done
[CASE] sort random property (200 runs, n 0..40) done
[CASE] linear search (found/not found/empty) done
[CASE] buildRanking compute-real + filter + sort done
[CASE] call stack demo output begin
Skor dihitung untuk 2 record VALID
Rank ID        Nama                    M1        M2         S              Status
1    UMKM002   Beta                 70.00    100.00     85.00               VALID
2    UMKM001   Alpha                30.00      0.00     15.00               VALID
[CASE] call stack demo output end
[CASE] call stack chain invoked done
ALL TESTS PASSED
===== EXIT:0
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
===== DONE

===== (FIX) Tambah include ranking.h di tests/test_stack.cpp lalu build ulang =====
===== CMD: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_stack
===== EXIT:0
===== CMD: ./test_stack
[CASE] stack kosong done
[CASE] push/pop/peek LIFO done
[CASE] stack penuh (101 push tolak, isi utuh) done
[CASE] undo ADD done
[CASE] undo EDIT done
[CASE] undo DELETE head/middle/tail/only done
[CASE] undo berurutan mengembalikan list persis done
[CASE] stack cleared on success load only done
[CASE] saveCsv write error + atomic done
[CASE] round-trip save->load identik (termasuk INVALID/DATA_INCOMPLETE) done
[CASE] manual origin default done
[CASE] round-trip presisi nilai + skor identik (1e-9) done
ALL TESTS PASSED
===== EXIT:0
```

## Catatan kegagalan sementara (diperbaiki)
- Build `test_stack` pertama gagal kompilasi karena `computeAllScores` belum dideklarasikan di `tests/test_stack.cpp` (lupa include `ranking.h` setelah menambah tes presisi). Diperbaiki dengan menambah `#include "../src/ranking.h"`, lalu build ulang dan `./test_stack` PASS.

## Ringkasan hasil

| Kelompok | Status |
|---|---|
| test_validation (baru) | PASS |
| test_stack (termasuk tes presisi baru) | PASS (setelah perbaikan include) |
| test_integration | PASS |
| test_m1 | PASS |
| test_m2 | PASS |
| test_linked_list | PASS |
| test_sort_search | PASS |
| e2e_menu.sh | PASS |

## Keterbatasan
- Pengujian bersifat fungsional/algoritmik pada console C++17; belum ada benchmark performa.
- `saveCsv` diuji gagal pada path tak bisa ditulis/rename-gagal-simulasi direktori; tidak mensimulasikan disk-full nyata.
- Tes presisi round-trip memverifikasi representasi nilai via parse ulang (toleransi 1e-9) dan kesamaan skor setelah hitung ulang; ini sesuai kebutuhan "nilai identik (toleransi 1e-9) dan skor sama".
- Demo web (`web/`) belum diaudit di tahap ini (bukan ruang lingkup tahap 10).

## Artefak
- Tidak ada binary, `data/umkm_saved.csv`, atau `*.tmp` yang ditinggalkan setelah pengujian (dicek dan dibersihkan).
