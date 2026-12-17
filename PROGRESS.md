# PROGRESS.md — K13 Pengelolaan Kinerja UMKM

## Status umum
- Tahap aktif: 12C — perbaikan bug demo web (dataset tidak termuat); tahap lain tidak dilanjutkan. PUBLISH_BLOCKED tetap berlaku.
- Model/Provider: Big Pickle via OpenCode (satu-satunya yang dipakai)
- Biaya: $0 (gratis). Tidak ada billing/upgrade.
- Last update: 2026-12-17 (tahap 12C: perbaikan bug `web/dataset.js` + tes paritas web)

## Ringkasan tahap (01–12)

| # | Tahap | Status | Bukti singkat |
|---|---|---|---|
| 01 | Analisis kebutuhan & spesifikasi | DONE | `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md` dibuat. Sumber: `01_analisis_spesifikasi.md` (spec K13) dibaca. Dokumen pembagian kelompok & workbook data dictionary: TIDAK DITEMUKAN di workspace (lihat Catatan). |
| 02 | Desain IPO & flowchart | DONE | `docs/design.md` dibuat (IPO umum+per modul M1/M2, struktur `Candidate`/`Node` singly linked list, pointer, menu, validasi/error handling, tie-break ranking, pseudocode, 6 flowchart Mermaid, analisis kompleksitas). Tidak ada source code aplikasi. |
| 03 | Generator 30 data sintetis (C++17) | DONE | `tools/generate_data.cpp`, `data/dataset_synthetic.csv` (31 baris = 1 header + 30 data), `docs/data_dictionary.md`, `.gitignore` dibuat. Compile/run PASS (lihat log). |
| 04 | Pointer + Linked List manual + CRUD | DONE | `src/umkm.h`, `src/umkm.cpp`, `tests/test_linked_list.cpp`, `data/test_fixtures/*`, `docs/linked_list_notes.md`, `README.md` (build cmd) dibuat. Compile+run test PASS (ASan+UBSan). Revisi ID-spasi: PASS. |
| 05 | Sort + Search manual + Call Stack | DONE | `src/sort_search.*`, `src/ranking.*`, `tests/test_sort_search.cpp`, `docs/algorithm_notes.md`. 2 tes (linked_list + sort_search) PASS (ASan+UBSan). |
| 06 | Implementasi M1 (Penjualan) | DONE | `src/m1.h`, `src/m1.cpp`, `tests/test_m1.cpp`, `docs/m1_method.md` dibuat; `docs/design.md` diperbarui. 3 tes (M1 + 2 lama) PASS (ASan+UBSan). `computeAllScores()` tetap stub. |
| 07 | Implementasi M2 (Keuangan) | DONE | `src/m2.h`, `src/m2.cpp`, `tests/test_m2.cpp`, `docs/m2_method.md`, `src/scoring.h/.cpp` dibuat; `src/m1.*`, `docs/m1_method.md`, `docs/design.md` disesuaikan (normalisasi bersama). 4 tes PASS (ASan+UBSan). `computeAllScores()` tetap stub. |
| 08 | Integrasi menu + ranking | DONE | `computeAllScores()` nyata (M1+M2, S=0.5M1+0.5M2), menu interaktif + input aman (`src/menu.*`, `src/main.cpp`), ranking + daftar non-VALID, `tests/test_integration.cpp`, `tests/e2e_menu.sh`, README/design diperbarui. 5 tes + E2E PASS (ASan+UBSan). Riwayat/Undo masih pesan tahap 09. |
| 09 | Stack LIFO manual + file handling | DONE | Stack array LIFO (`history_stack.*`) + integrasi menu 10/11, saveCsv atomik + error, round-trip identik (termasuk INVALID/DATA_INCOMPLETE). Tes stack+regresi+e2e PASS (ASan+UBSan). |
| 10 | Pengujian | DONE | Presisi simpan `setprecision(15)` (round-trip). `test_validation.cpp` + fixture campuran + tes presisi round-trip skor. Semua tes + e2e PASS (ASan+UBSan). Laporan: `docs/testing_report.md`. |
| 11 | Validasi & sensitivitas | DONE | `tools/validate_independent.cpp` (hitung ulang terpisah, PASS selisih < 1e-9) + `tools/sensitivity.cpp` (WHAT-IF 0.40/0.60,0.50/0.50,0.60/0.40, sort manual). Laporan: `docs/validation_report.md`. Semua tes+e2e regresi PASS. |
| 12 | Dokumentasi, demo web, audit/publikasi | 12A DONE / 12B DONE / PUBLISH_BLOCKED | Web+paritas PASS. README/USER_GUIDE/AUDIT/SUBMISSION_CHECKLIST+zip script selesai. Publish/Pages ditahan (butuh persetujuan eksplisit semua anggota). |

## Catatan penting
- **Sumber yang tersedia:** `00_README.md`, `01_analisis_spesifikasi.md` s.d. `12_dokumentasi_demo_audit.md` (prompt pack), `PROJECT_SPEC.md`, `AGENTS.md`. Tidak ada file workbook data dictionary (.xlsx/.csv) maupun dokumen pembagian kelompok terpisah di workspace.
- **Tindakan:** Spesifikasi K13 (modul, indikator, bobot, formula, catatan domain) disalin apa adanya dari `01_analisis_spesifikasi.md`. Tidak ada pengubahan bobot/formula.
- **Revisi PROJECT_SPEC.md setelah review (sebelum tahap 02):** (1) field M2 diperjelas: `pendapatan` & `totalBiaya` sebagai field sumber; `keuntunganBersih/efisiensiBiaya/marginKeuntungan` dihitung; `totalBiaya==0` atau `pendapatan==0` => `INVALID`+catatan; (2) tie-break ranking ditetapkan (S desc, M1 desc, ID asc); (3) struktur data diperjelas ke singly linked list (`head`, `next`, tanpa `prev`) dengan `struct Candidate` dan `struct Node`; (4) pemisahan file: `data/dataset_synthetic.csv` sumber read-only (dari `tools/generate_data.cpp`), Simpan ke `data/umkm_saved.csv`, Muat prioritas `umkm_saved.csv` lalu fallback `dataset_synthetic.csv`; (5) typo "diarang"->"dikarang". 
- **FULL STOP:** terjadi pada 2026-12-15 dan 2026-12-16 (Big Pickle "Free usage exceeded" / batas pesan gratis harian, di dua akun GitHub). Tidak ada subscribe/billing, tidak ada ganti model. Pekerjaan dilanjutkan setelah limit pulih. Pindah akun GitHub atas izin dosen (grup kelas). OpenCode diperbarui ke v2 lewat `opencode upgrade --major`.
- **Catatan:** pada 2026-12-16 sempat terkirim satu prompt dengan model terpilih bukan Big Pickle (via GitHub Copilot); ditolak oleh layanan (Forbidden), tidak ada file yang berubah. Prompt dikirim ulang dengan Big Pickle.
- **Publikasi:** belum diminta; belum ada persetujuan publikasi. Status: `PUBLISH_BLOCKED` (belum ada izin eksplisit seluruh anggota).
- 2026-12-16 malam: FULL STOP, limit harian Big Pickle habis saat akan memulai tahap 09. Tidak ada perubahan file. Lanjut setelah limit pulih. Pindah ke akun GitHub kedua (daminko-aleph) atas izin dosen di grup kelas, karena limit Big Pickle akun pertama habis.
- 2026-12-16 malam: akun kedua (daminko-aleph) juga kena limit harian Big Pickle saat akan memulai tahap 09. FULL STOP, tidak ada perubahan file. Menunggu pemulihan limit (sekitar 1 jam, dugaan ~22:30 WIB).

## Log tahap 01
- Dibaca: `00_README.md`, `01_analisis_spesifikasi.md`, `README.md` (cek keberadaan sumber).
- Pencarian sumber: `find` untuk *pembagian*kelompok*, *dictionary*, *workbook*, *.xlsx/*.csv/*.pdf* -> tidak ada.
- Dibuat: `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md`.
- Revisi pasca-review: `PROJECT_SPEC.md` saja (poin revisi tercatat di Catatan penting).
- Build/test: `NOT RUN` (tahap 01 tidak mencakup coding; tidak ada source C++).

## Log tahap 02
- Dibaca: `00_README.md`, `PROJECT_SPEC.md` (revisi), `AGENTS.md`, `PROGRESS.md`, `02_desain_ipo_flowchart.md`.
- Dibuat: `docs/design.md` (IPO keseluruhan + IPO M1/M2, struktur `Candidate`/`Node` singly linked list, penggunaan pointer, menu, validasi/error handling, aturan ranking+tie-break, pseudocode, 6 flowchart Mermaid: alur utama, input/validasi, hitung skor, sorting/ranking, searching, simpan/muat; analisis kompleksitas).
- Revisi desain (pasca-review): (1) flowchart 8.3/semua Mermaid diberi label kutip agar valid (termasuk ekspresi dengan kurung); (2) muat CSV transaksional sesuai Prompt 04/09 — format rusak (kolom salah/teks di angka) => gagal + nomor baris, tanpa record parsial, data aktif tidak berubah; record format benar tapi nilai tidak sah => dimuat sebagai `INVALID`/`DATA_INCOMPLETE` (bagian 5 + flowchart 8.6); (3) `showRanking()` wajib panggil `computeAllScores()` sebelum sort; flowchart 8.4 + pseudocode diperbarui; ditambah bagian Call Stack (`main->runMenu->showRanking->computeAllScores/buildRanking->normalizeBenefit/selectionSort` + urutan masuk/keluar); (4) validasi `pendapatan < 0 || totalBiaya < 0` => INVALID ditambah di pseudocode 7.3, flowchart 8.2, tabel bagian 5; (5) toleransi tie-break skor desimal `EPS=1e-9`; kompleksitas muat CSV diperjelas O(n) dengan tail / O(n^2) tanpa tail; menu "Muat ulang dataset sumber" ditambah; `MAX_STACK=100` dan arti undo ADD/EDIT/DELETE ditetapkan; Muat/Muat ulang mengganti list lama hanya setelah muat sementara sukses.
- Revisi desain (lanjutan): (1) flowchart 8.2 cabang "Format numerik valid? Tidak" diubah jadi "Muat CSV: gagal + nomor baris; Input manual: tolak/minta ulang" (bukan set INVALID); (2) pseudocode 7.1 dipisah: `main()` memanggil `runMenu(head,stack)` (selaras rantai Call Stack bagian 9); (3) aturan ditambah: stack riwayat dikosongkan (`initStack`) setiap kali list aktif berhasil diganti oleh Muat/Muat ulang sumber (diperbarui bagian 5, 7.2, 8.6).
- Tidak ada source code aplikasi dibuat/diubah. Tidak ada bobot/formula diubah.
- Build/test: `NOT RUN` (tahap 02 desain/dokumen; tidak ada kode yang dikompilasi).

## Log tahap 03
- Dibaca: `00_README.md`, `PROJECT_SPEC.md`, `docs/design.md`, `AGENTS.md`, `PROGRESS.md`, `03_generator_30_data_cpp17.md`.
- Dibuat: `tools/generate_data.cpp` (C++17, `<random>`, seed 42, 30 record, field sesuai Candidate termasuk `pendapatan`/`totalBiaya`; turunan M2 dihitung; ada kasus batas/rugi/pertumbuhan negatif/tie UMKM003-UMKM004; semua VALID). `data/dataset_synthetic.csv` (header+30 baris, `data_origin=SYNTHETIC`, `seed=42`). `docs/data_dictionary.md`. `.gitignore` (binary `generate_data`/`app`, `data/umkm_saved.csv`, dll; binary tidak disertakan repo).
- Perintah & hasil aktual:
  - `g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data` -> EXIT:0 (PASS)
  - `./generate_data` -> `OK: wrote 30 rows to data/dataset_synthetic.csv (seed=42)` EXIT:0 (PASS)
  - `wc -l data/dataset_synthetic.csv` -> `31 data/dataset_synthetic.csv` (PASS, 30 data + header)
  - Validasi status: `status_VALID=30`, `bad_numeric=0`, `rows=30` (PASS)
  - Tie check: UMKM003 & UMKM004 identik (PASS)
  - `rm -f generate_data` (binary dibersihkan). `git check-ignore -v generate_data data/umkm_saved.csv` -> keduanya diabaikan (PASS).
- Revisi pasca-review: `docs/data_dictionary.md` saja — (1) rentang aktual dataset dipisah dari batas aturan/desain (pertumbuhan -22.04..35.00; frekuensi 5..121; min/max aktual semua kolom); (2) ditambah bagian Distribusi (distribusi generator per variabel: penjualan 20–500, harga 25.000–120.000, costRatio 0,45–1,25 +0,05 bila pertumbuhan negatif, noise pertumbuhan ±8, noise frekuensi ±3; ringkasan min/max aktual); (3) dinyatakan UMKM001–UMKM005 manual kasus uji, UMKM006–UMKM030 dibangkitkan seed 42; kualifikasi reproduksibilitas (identik pada g++/libstdc++ yang sama; `<random>` bisa beda antar compiler). Tidak ada kode/CSV/file lain diubah.
- Build/test ringkas: compile PASS, run PASS, row-count PASS. Tidak ada binary di repo.

## Log tahap 04
- Dibaca: `00_README.md`, `PROJECT_SPEC.md`, `docs/design.md`, `docs/data_dictionary.md`, `AGENTS.md`, `PROGRESS.md`, `04_pointer_linked_list_crud.md`.
- Dibuat: `src/umkm.h`, `src/umkm.cpp` (struct `Candidate`/`Node`, singly linked list head+next, insert/traverse/find/update/delete/count/clear, validateAndDerive, loadCsvTransactional, saveCsv). `tests/test_linked_list.cpp`. Fixture terpisah: `data/test_fixtures/invalid_values.csv`, `malformed_bad_number.csv`, `malformed_columns.csv`, `duplicate_id.csv`. `docs/linked_list_notes.md`. `README.md` diperbarui (perintah build). `.gitignore` ditambah `test_linked_list`.
- Keputusan implementasi (sesuai desain): muat CSV transaksional (temp list; format rusak/kolom salah/angka tidak valid/ID duplikat => gagal + nomor baris, tanpa record parsial, data aktif tidak berubah). Field kosong numerik => status `DATA_INCOMPLETE` (tetap dimuat). `totalBiaya==0`/`pendapatan==0`/nilai negatif tidak sah => `INVALID`.
- Perintah & hasil aktual:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -g tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list` -> EXIT:0 (PASS; warning unused function diperbaiki lalu compile bersih)
  - `./test_linked_list` (awal) -> EXIT:134, assertion gagal pada fixture invalid (parse kosong diperlakukan format rusak) (FAIL, diperbaiki)
  - setelah perbaikan parse (EMPTY=>DATA_INCOMPLETE, BAD=>format error): compile EXIT:0, run EXIT:0, output: `[PASS] empty list`, `[PASS] insert/find/update/duplicate`, `[PASS] delete head/middle/tail`, `[PASS] load 30-row dataset`, `[PASS] fixture invalid values loaded with statuses`, `[PASS] malformed csv fails with line number and no partial load`, `[PASS] duplicate id fails transactional`, `[PASS] missing file handled`, `ALL TESTS PASSED` (PASS)
- Revisi pasca-review tahap 04 (hanya `src/umkm.cpp`, `src/umkm.h`, `tests/test_linked_list.cpp`; plus catatan `docs/design.md` & README): (1) parser angka tolak non-finite (`nan`,`inf`) dan overflow (`errno==ERANGE` / range int) sebagai format rusak; `validateAndDerive` tambah guard `std::isfinite` (manual non-finite => INVALID); (2) `namaUsaha` berisi koma/kutip/newline => INVALID+catatan (sementara sebelum escaping tahap 09); (3) `insertNode`/`updateNodeById` memanggil `validateAndDerive` sendiri; (4) tes ganti `assert` ke makro `CHECK` (selalu eksekusi, hitung gagal, exit non-zero), tambah cek T001 DATA_INCOMPLETE + errorLine/pesan, tambah tes nan/inf/overflow dan nama berkoma; (5) `docs/design.md` dicatat: ID kosong/ID duplikat/kolom non-finite-overflow => muat gagal + nomor baris; (6) README: cara build/run dari root, tanpa `-DNDEBUG`.
- Revisi lanjutan tahap 04 (hanya `src/umkm.cpp`, `tests/test_linked_list.cpp`, `docs/linked_list_notes.md`, `data/test_fixtures/*`): (1) `insertNode`/`updateNodeById` menolak (return false + pesan, record tidak disimpan) bila `namaUsaha` mengandung koma/kutip/newline; tes disesuaikan + tambah roundtrip simpan->muat (termasuk record INVALID dan DATA_INCOMPLETE bernama aman, file temp di `/tmp`); (2) fixture `malformed_nan/inf/overflow.csv` dijadikan statis di `data/test_fixtures/`, `writeFile` dihapus (tes tidak menulis ke repo); (3) `linked_list_notes.md` dikoreksi (insertNode O(n), appendNode O(1)), tambah ilustrasi alamat node konseptual, catat aturan nan/inf/overflow/nama terlarang.
- Revisi lanjutan (ID): (1) ID dibatasi huruf/angka/`-`/`_`; `insertNode` tolak ID terlarang (return false+pesan), `validateAndDerive` set INVALID, muat CSV anggap ID terlarang format rusak (gagal+nomor baris); (2) tes tambah ID `U,1`/`U"1`/`U 1` ditolak + fixture `malformed_bad_id.csv`; (3) tambah `#include <cstdio>` di tes (`std::remove`); (4) `linked_list_notes.md` diperbarui.
- Hasil aktual (dari root repo, setelah revisi ID):
  - `g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -g tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list` -> EXIT:0 (PASS)
  - `./test_linked_list` -> EXIT:0, output: `[CASE] empty list done`, `[CASE] insert/find/update/duplicate done`, `[CASE] delete head/middle/tail done`, `[CASE] load 30-row dataset done`, `[CASE] fixture invalid values done`, `[CASE] malformed csv no partial load done`, `[CASE] duplicate id fails transactional done`, `[CASE] missing file handled done`, `[CASE] nan/inf/overflow rejected done`, `[CASE] bad ID rejected done`, `[CASE] comma-name rejected + non-finite guard done`, `[CASE] save/load roundtrip done`, `ALL TESTS PASSED` (PASS)
- ASan+UBSan: tidak ada error/leak terlapor. Binary test dihapus. Tahap 04 **DONE** (semua tes lolos).

- Revisi tahap 04 (spasi ID, 2026-12-16): `validateAndDerive` dan `insertNode` kini memvalidasi ID mentah dengan `isValidIdChars(v.id/c.id)` (tanpa `trim`), sehingga ID ber-spasi depan/belakang ditolak; pengecekan ID kosong tetap pakai `trim`. Tes ditambah: insertNode menolak `"U1 "` dan `" U2"`, menerima `"OK-1_a"`, dan setelah save+load ID tetap persis sama. `docs/linked_list_notes.md` diperbarui. Bukti build+run ada di Log tahap 05 (tes gabungan, PASS).

## Log tahap 05
- Perbaikan gabungan tahap 04/05 (2026-12-16). Tidak ada git push, tidak lanjut tahap 06.
- Perubahan kode/doc: `src/umkm.cpp` (ID raw, tanpa trim), `tests/test_linked_list.cpp` (kasus spasi ID + roundtrip persis), `tests/test_sort_search.cpp` (hapus `<sstream>`, tambah komentar TODO pada CHECK "STUB", tambah tes properti acak 200 putaran n 0..40), `src/ranking.cpp` (komentar demo tahap 05 -> diganti menu asli tahap 08), `docs/design.md` (rantai call stack bagian 9/7.5/flowchart 8.4 disamakan dengan kode), `docs/algorithm_notes.md` (rantai call stack + catatan linearSearchByNama case-sensitive/persis + catatan EPS), `docs/linked_list_notes.md` (aturan ID tanpa spasi).
- Perintah & output asli (dari root repo):

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list`

Output:
```text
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
```

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp -o test_sort_search && ./test_sort_search`

Output:
```text
[CASE] sort empty done
[CASE] sort one element done
[CASE] sort reverse order done
[CASE] sort tie-break (M1 desc, ID asc, EPS) done
[CASE] sort random property (200 runs, n 0..40) done
[CASE] linear search (found/not found/empty) done
[CASE] buildRanking filter+sort+stub note done
[CASE] call stack demo output begin
=== Demo Call Stack (tahap 05) ===
computeAllScores: STUB (M1/M2/S belum dihitung; skor memakai nilai yang sudah ada)
Rank ID        Nama                    M1        M2         S
1    UMKM002   Beta                 70.00     90.00     80.00
2    UMKM001   Alpha                60.00     60.00     60.00
[CASE] call stack demo output end
[CASE] call stack chain invoked done
ALL TESTS PASSED
```

- Hasil: kedua tes PASS (exit 0), ASan+UBSan aktif. Binary test dihapus setelah run.

## Log tahap 06
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/design.md` (2.1, 7.4, 9), `src/umkm.h`, `src/ranking.h`, `06_implementasi_m1.md`.
- Dibuat: `src/m1.h`, `src/m1.cpp` (normalizeBenefit, tiga fungsi konversi per indikator, konstanta bobot 0.50/0.30/0.20 + `m1WeightsAreValid()`, `computeM1Scores(Node*)` dengan traversal pointer), `tests/test_m1.cpp` (makro CHECK), `docs/m1_method.md`.
- Diubah: `docs/design.md` (catatan ringkas 7.4 + 9: `normalizeBenefit`/`computeM1Scores` di `src/m1.*`; penyambungan ke `computeAllScores()` ditunda ke tahap 07/08).
- Tidak diubah: `src/ranking.cpp` (`computeAllScores()` tetap stub tahap 05), `src/umkm.cpp`. Tidak menghitung M2/S; tidak memakai `std::sort`/`std::find`/`std::list`/`std::stack`.
- Perintah & output asli (dari root repo):

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/umkm.cpp -o test_m1 && ./test_m1`

Output:
```text
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M1 total 100% done
[CASE] manual 4-record example + non-VALID unaffected done
[CASE] single VALID (all max==min) => M1 50 done
[CASE] negative growth + per-indicator max==min done
[CASE] no VALID records leaves data unchanged done
[CASE] dataset 30 record: skorM1 0..100 + ekstrem wajar done
ALL TESTS PASSED
```

Perintah (regresi tes lama):
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list`

Output:
```text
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
```

Perintah (regresi tes lama):
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp -o test_sort_search && ./test_sort_search`

Output:
```text
[CASE] sort empty done
[CASE] sort one element done
[CASE] sort reverse order done
[CASE] sort tie-break (M1 desc, ID asc, EPS) done
[CASE] sort random property (200 runs, n 0..40) done
[CASE] linear search (found/not found/empty) done
[CASE] buildRanking filter+sort+stub note done
[CASE] call stack demo output begin
=== Demo Call Stack (tahap 05) ===
computeAllScores: STUB (M1/M2/S belum dihitung; skor memakai nilai yang sudah ada)
Rank ID        Nama                    M1        M2         S
1    UMKM002   Beta                 70.00     90.00     80.00
2    UMKM001   Alpha                60.00     60.00     60.00
[CASE] call stack demo output end
[CASE] call stack chain invoked done
ALL TESTS PASSED
```

- Hasil: ketiga tes PASS (exit 0), ASan+UBSan aktif, tanpa warning kompilasi. Binary `test_m1`, `test_linked_list`, `test_sort_search` dihapus setelah run.
- Bukti dataset: ekstrem seed 42 (jual UMKM001=20 / UMKM002=500, tumbuh UMKM028=-22.04 / UMKM002=35, freq UMKM001=5 / UMKM019=121) cocok; semua `skorM1` VALID dalam 0..100 dan sama dengan hitung ulang independen (toleransi 1e-9).
- Belum selesai / tidak dikerjakan: M2, `S`, ranking aktual, integrasi menu (tahap 07/08). Tidak ada git push.

## Log tahap 07
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/design.md` (2.2, 7.3, 7.4, 9), `docs/m1_method.md`, `src/umkm.h`, `src/m1.h`, `src/m1.cpp`, `07_implementasi_m2.md`.
- Dibuat: `src/scoring.h`, `src/scoring.cpp` (`normalizeBenefit()` bersama, tanda tangan identik dengan versi lama), `src/m2.h`, `src/m2.cpp` (bobot 0.50/0.30/0.20 + `m2WeightsAreValid()`, tiga fungsi konversi, `computeM2Scores(Node*)` dua traversal pointer), `tests/test_m2.cpp` (CHECK), `docs/m2_method.md`.
- Diubah: `src/m1.h` (menyertakan `scoring.h`, deklarasi `normalizeBenefit` dipindah) dan `src/m1.cpp` (definisi `normalizeBenefit` dipindah; perilaku M1 tidak berubah); `docs/m1_method.md` (lokasi normalisasi bersama); `docs/design.md` (catatan ringkas 7.4 + 9).
- Tidak diubah: `src/ranking.cpp` (`computeAllScores()` tetap stub sampai tahap 08), `src/umkm.cpp` (field turunan tetap hasil `validateAndDerive`). Tidak menghitung `S`; tidak memakai `std::sort`/`std::find`/`std::list`/`std::stack`.
- Perintah & output asli (dari root repo):

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2 && ./test_m2`

Output:
```text
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M2 total 100% done
[CASE] manual 4-record example done
[CASE] rugi/negatif VALID + skor benar done
[CASE] INVALID/DATA_INCOMPLETE diabaikan + tidak diubah done
[CASE] satu VALID => 50; tanpa VALID tidak mengubah done
[CASE] dataset 30 record: skorM2 0..100, hitung ulang, 8 rugi < untung terbaik done
ALL TESTS PASSED
```

Perintah (regresi M1 setelah refactor normalisasi):
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1 && ./test_m1`

Output:
```text
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M1 total 100% done
[CASE] manual 4-record example + non-VALID unaffected done
[CASE] single VALID (all max==min) => M1 50 done
[CASE] negative growth + per-indicator max==min done
[CASE] no VALID records leaves data unchanged done
[CASE] dataset 30 record: skorM1 0..100 + ekstrem wajar done
ALL TESTS PASSED
```

Perintah (regresi tes lama):
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list`

Output:
```text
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
```

Perintah (regresi tes lama):
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp -o test_sort_search && ./test_sort_search`

Output:
```text
[CASE] sort empty done
[CASE] sort one element done
[CASE] sort reverse order done
[CASE] sort tie-break (M1 desc, ID asc, EPS) done
[CASE] sort random property (200 runs, n 0..40) done
[CASE] linear search (found/not found/empty) done
[CASE] buildRanking filter+sort+stub note done
[CASE] call stack demo output begin
=== Demo Call Stack (tahap 05) ===
computeAllScores: STUB (M1/M2/S belum dihitung; skor memakai nilai yang sudah ada)
Rank ID        Nama                    M1        M2         S
1    UMKM002   Beta                 70.00     90.00     80.00
2    UMKM001   Alpha                60.00     60.00     60.00
[CASE] call stack demo output end
[CASE] call stack chain invoked done
ALL TESTS PASSED
```

- Hasil: keempat tes PASS (exit 0), ASan+UBSan aktif, tanpa warning kompilasi. Binary `test_m2`, `test_m1`, `test_linked_list`, `test_sort_search` dihapus setelah run.
- Bukti dataset: 30 record VALID, `skorM2` 0..100, cocok dengan hitung ulang independen (toleransi 1e-9); 8 record rugi tetap `VALID` dan skorM2-nya lebih rendah dari record untung terbaik.
- Belum selesai / tidak dikerjakan: skor akhir `S`, ranking aktual, integrasi menu (tahap 08). Tidak ada git push.

## Log tahap 08
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/design.md` (4, 5, 6, 7.1, 7.4, 7.5, 9), `src/*.h`, `src/ranking.cpp`, `src/ranking.h`, `tests/test_sort_search.cpp`, `08_integrasi_menu_ranking.md`.
- Diubah: `src/ranking.h`/`src/ranking.cpp` (`computeAllScores()` nyata: panggil `computeM1Scores` + `computeM2Scores`, lalu isi `skorAkhir = 0.50*M1 + 0.50*M2` untuk record VALID; `note` ringkas; `showRanking()` menampilkan Status + daftar non-VALID beserta alasan; `runMenu` demo dihapus), `tests/test_sort_search.cpp` (tanpa pengecekan STUB; `buildRanking` memakai data hasil `validateAndDerive`, skor dihitung otomatis; tes sort murni tetap skor manual; call stack memanggil `showRanking`), `docs/design.md` (7.1, 7.2, 7.4, 7.5, 9), `README.md`, `.gitignore`.
- Dibuat: `src/menu.h`, `src/menu.cpp` (`readMenuChoice`, `readNonEmptyLine`, `readRawLine`, `readDoubleValue`, `readIntValue`, `loadDataFromPath`/`loadDataAuto` replace-after-success, menu 13 pilihan dengan input aman), `src/main.cpp`, `tests/test_integration.cpp`, `tests/e2e_menu.sh`.
- Tidak diubah: `src/m1.*`, `src/m2.*`, `src/scoring.*`, `src/umkm.*`, `data/dataset_synthetic.csv`. Tidak memakai `std::sort`/`std::find`/`std::list`/`std::stack`. Riwayat dan Undo masih menampilkan pesan "belum tersedia, diimplementasikan di tahap 09" (Stack LIFO menyusul).
- Perintah & output asli (dari root repo):

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_integration.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp src/sort_search.cpp src/menu.cpp -o test_integration && ./test_integration`

Output:
```text
[CASE] ranking dataset 30 record + urutan + S done
[CASE] non-VALID excluded + min/max unchanged done
[CASE] safe input (non-angka, kosong, rentang, EOF) done
ALL TESTS PASSED
```

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1 && ./test_m1`

Output:
```text
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M1 total 100% done
[CASE] manual 4-record example + non-VALID unaffected done
[CASE] single VALID (all max==min) => M1 50 done
[CASE] negative growth + per-indicator max==min done
[CASE] no VALID records leaves data unchanged done
[CASE] dataset 30 record: skorM1 0..100 + ekstrem wajar done
ALL TESTS PASSED
```

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2 && ./test_m2`

Output:
```text
[CASE] normalize BENEFIT + konversi per indikator done
[CASE] bobot M2 total 100% done
[CASE] manual 4-record example done
[CASE] rugi/negatif VALID + skor benar done
[CASE] INVALID/DATA_INCOMPLETE diabaikan + tidak diubah done
[CASE] satu VALID => 50; tanpa VALID tidak mengubah done
[CASE] dataset 30 record: skorM2 0..100, hitung ulang, 8 rugi < untung terbaik done
ALL TESTS PASSED
```

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list`

Output:
```text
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
```

Perintah:
`g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o test_sort_search && ./test_sort_search`

Output:
```text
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
```

Perintah:
`chmod +x tests/e2e_menu.sh && tests/e2e_menu.sh`

Output:
```text
PASS: build app
PASS: app keluar dengan exit 0
PASS: muat 30 record dataset
PASS: tampil semua data
PASS: hitung skor nyata
PASS: tabel komponen skor
PASS: ranking peringkat 1 UMKM002
PASS: riwayat belum tersedia
PASS: undo belum tersedia
PASS: cari berdasarkan ID
PASS: tambah data
PASS: cari berdasarkan nama
PASS: ubah data
PASS: hapus data
PASS: input non-angka ditolak
PASS: keluar lewat menu 0
PASS: EOF keluar dengan rapi
E2E MENU PASSED
```

- Hasil: kelima tes satuan dan E2E PASS (exit 0), ASan+UBSan aktif untuk build tes dan app, tanpa warning kompilasi. Binary `test_integration`, `test_m1`, `test_m2`, `test_linked_list`, `test_sort_search`, `app` dihapus setelah run; `data/umkm_saved.csv` tidak ditinggalkan skrip (cadangan lama dikembalikan bila ada).
- Bukti integrasi: 30 record VALID; rank 1 `UMKM002` S≈93.767042861, terakhir `UMKM001` S≈4.174410133; `UMKM003` tepat di depan `UMKM004` dengan S identik; S = 0.5*M1 + 0.5*M2 untuk semua baris (1e-9); penambahan record `DATA_INCOMPLETE`/`INVALID` tidak mengubah skor/min-max record VALID.
- Belum selesai / tidak dikerjakan: Stack LIFO manual (Riwayat/Undo) dan perbaikan file handling lanjutan (tahap 09). Tidak ada git push, commit, atau publikasi.

## Kendala terbuka
- Dokumen sumber pembagian kelompok & workbook data dictionary tidak tersedia di workspace; perlu disuplai pengguna untuk verifikasi silang formal.
- 2026-12-16: Limit harian Big Pickle pulih; pekerjaan tahap 04/05 dilanjutkan (tanpa ganti model/provider).

## Log tahap 09
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/design.md`, `src/umkm.h/.cpp`, `src/menu.h/.cpp`, `09_stack_filehandling.md`.
- Dibuat: `src/history_stack.h`, `src/history_stack.cpp` (struct `HistoryAction` ADD/EDIT/DELETE + `sebelum/sesudah/posisi`, `HistoryStack` array `MAX_STACK=100`, `initStack/isEmpty/isFull/push/pop/peek/stackSize/displayHistory/undoAction`).
- Diubah: `src/umkm.h/.cpp` (field `dataOrigin`/`seed` di `Candidate`, load/save menyimpan origin+seed apa adanya, seed tidak-valid => muat gagal transaksional; `saveCsv` atomik: tulis `.tmp` lalu `rename`, cek error buka/tulis/flush/close/rename, hapus `.tmp` saat gagal; `indexOfNodeId`), `src/menu.h/.cpp` (tanda tangan `runMenu`/load menerima `HistoryStack&`; push riwayat saat ADD/EDIT/DELETE sukses, gagal tidak push; menu 10 tampil riwayat LIFO, menu 11 undo pop + balik aksi + `validateAndDerive` ulang; stack dikosongkan hanya saat muat sukses), `src/main.cpp` (buat/init stack), `tests/e2e_menu.sh` (riwayat/undo ADD/EDIT/DELETE, undo kosong, simpan lalu muat, cek ranking peringkat 1 `UMKM002` skor `93.77`, cek tidak ada sisa `.tmp`/`umkm_saved.csv`/binary), `README.md`, `docs/design.md` (3.4/5/7.1), `docs/data_dictionary.md` (origin/seed), `.gitignore` (`test_stack`, `data/*.tmp`), `tests/test_integration.cpp` tidak diubah fungsional.
- Tes baru: `tests/test_stack.cpp` (stack kosong, push/pop/peek LIFO, penuh 101 push ditolak isi utuh, pop kosong, undo ADD, undo EDIT, undo DELETE head/middle/tail/only, undo berurutan mengembalikan list persis semua field+urutan, stack dikosongkan setelah muat sukses dan tidak berubah setelah muat gagal, saveCsv ke jalur tak bisa ditulis return false+pesan tanpa merusak file lama, round-trip identik termasuk INVALID/DATA_INCOMPLETE dan origin/seed).
- Perintah & output aktual (dari root repo):
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_stack && ./test_stack` -> EXIT:0
    - `[CASE] stack kosong done` ... `[CASE] round-trip save->load identik (termasuk INVALID/DATA_INCOMPLETE) done` / `ALL TESTS PASSED`
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_integration.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_integration && ./test_integration` -> EXIT:0 (`ALL TESTS PASSED`)
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1 && ./test_m1` -> EXIT:0 (`ALL TESTS PASSED`)
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2 && ./test_m2` -> EXIT:0 (`ALL TESTS PASSED`)
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list` -> EXIT:0 (`ALL TESTS PASSED`)
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o test_sort_search && ./test_sort_search` -> EXIT:0 (`ALL TESTS PASSED`)
  - `bash tests/e2e_menu.sh` -> EXIT:0 (`PASS: ranking peringkat 1 UMKM002 skor 93.77`, `PASS: riwayat tampil ADD/EDIT/DELETE`, `PASS: undo DELETE/EDIT/ADD berhasil`, `PASS: undo saat kosong ditolak`, `PASS: simpan ke umkm_saved.csv`, `PASS: muat dari umkm_saved.csv`, `PASS: .tmp tidak tertinggal`, `E2E MENU PASSED`)
- Hasil: semua tes PASS (ASan+UBSan aktif), binary test dibersihkan. `data/umkm_saved.csv` dan `.tmp` tidak tertinggal.
- Kendala/keputusan: record tambah manual diberi `dataOrigin="MANUAL"`, `seed=0` dan disimpan/dimuat apa adanya (format CSV tetap 14 kolom). Muat CSV sekarang menyimpan `data_origin`/`seed` dari file (bukan hardcode SYNTHETIC/42). Seed tidak-valid diperlakukan format rusak (muat gagal transaksional, tanpa mengubah data aktif) — konsisten dengan kebijakan format-rusak.
- FULL STOP: tidak ada. Tidak ada git push / tidak lanjut tahap 10.

## Log tahap 10
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/design.md`, `src/umkm.cpp/.h`, `src/ranking.cpp`, `src/menu.cpp`, `src/scoring.*`, `src/m1.cpp`, `src/m2.cpp`, `src/history_stack.*`, `tests/test_stack.cpp`, `tests/test_integration.cpp`, `tests/test_m1.cpp`, `tests/test_m2.cpp`, `tests/test_linked_list.cpp`, `tests/test_sort_search.cpp`, `tests/e2e_menu.sh`, `10_pengujian.md`.
- Diubah: `src/umkm.cpp` (`candidateToCsvRow`/`formatNumber`: simpan numerik `std::setprecision(15)` + `std::defaultfloat` agar round-trip presisi; tampilan tetap 2 desimal di output). `data/dataset_synthetic.csv` tidak diubah.
- Dibuat: `tests/test_validation.cpp` (CHECK) — validasi (ID kosong/terlarang, nama kosong/berkoma, non-finite, negatif, biaya nol, pendapatan nol, pertumbuhan negatif tetap VALID), batas (0 penjualan/frekuensi), satu VALID => skor 50, semua non-VALID, list kosong, min==max => 50, dataset 30 hitung ulang independen, malformed fixtures gagal+nomor baris+no partial, fixture campuran termuat. `data/test_fixtures/mixed_valid_incomplete_invalid.csv`. `docs/testing_report.md`.
- Tes ditambah: `tests/test_stack.cpp` `testRoundTripPreciseValues()` (jumlahPenjualan 1234.5678, pertumbuhan 12.3456, pendapatan 1000.555, totalBiaya 333.3333; save->load; nilai & M1/M2/S identik, toleransi 1e-9).
- Diperbarui: `README.md` (perintah test_validation), `.gitignore` (test_validation binary), `PROGRESS.md`.
- Perintah (dari root, `-g -fsanitize=address,undefined`):
  - `g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_validation.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp src/history_stack.cpp -o test_validation && ./test_validation` -> EXIT:0, `ALL TESTS PASSED`.
  - `g++ ... tests/test_stack.cpp ... -o test_stack` -> EXIT:1 (kompilasi: `computeAllScores` belum dideklarasikan; diperbaiki tambah `#include "../src/ranking.h"` di `tests/test_stack.cpp`), build ulang -> EXIT:0, `./test_stack` -> EXIT:0, `ALL TESTS PASSED` (termasuk `[CASE] round-trip presisi nilai + skor identik (1e-9) done`).
  - `g++ ... tests/test_integration.cpp ... && ./test_integration` -> EXIT:0, `ALL TESTS PASSED`.
  - `g++ ... tests/test_m1.cpp ... && ./test_m1` -> EXIT:0, `ALL TESTS PASSED`.
  - `g++ ... tests/test_m2.cpp ... && ./test_m2` -> EXIT:0, `ALL TESTS PASSED`.
  - `g++ ... tests/test_linked_list.cpp ... && ./test_linked_list` -> EXIT:0, `ALL TESTS PASSED`.
  - `g++ ... tests/test_sort_search.cpp ... && ./test_sort_search` -> EXIT:0, `ALL TESTS PASSED`.
  - `bash tests/e2e_menu.sh` -> EXIT:0, `E2E MENU PASSED` (termasuk ranking UMKM002 93.77, riwayat/undo, simpan/muat, no .tmp/binary/saved tertinggal).
- Hasil: semua tes PASS (ASan+UBSan aktif). Output asli lengkap disimpan di `docs/testing_report.md`.
- Kendala: kegagalan kompilasi sementara pada test_stack (include kurang) — diperbaiki, bukti tercatat di laporan.
- FULL STOP: tidak ada. Tidak ada git push / tidak lanjut tahap 11.

## Log tahap 11
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `docs/m1_method.md`, `docs/m2_method.md`, `src/ranking.h/.cpp`, `src/sort_search.h`, `11_validasi_sensitivitas.md`.
- Dibuat: `tools/validate_independent.cpp` (hitung ulang M1/M2/S independen dari CSV, tidak memanggil `src/m1.cpp`/`m2.cpp`/`scoring.cpp`; bandingkan dengan `computeAllScores` aplikasi; PASS bila selisih < 1e-9). `tools/sensitivity.cpp` (WHAT-IF bobot M1/M2 0.40/0.60, 0.50/0.50, 0.60/0.40 memakai skor M1/M2 aplikasi; selection sort manual; lapor perubahan top-5, jumlah pindah peringkat, max shift, Spearman rho). `docs/validation_report.md`.
- Diperbarui: `README.md` (cara build/run tools), `PROGRESS.md`.
- Perintah & output aktual (dari root, `-g -fsanitize=address,undefined`):
  - `g++ ... tools/validate_independent.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/validate_independent && ./tools/validate_independent` -> EXIT:0. Hasil: 30 record dibaca/VALID, selisih terbesar 0.000000000 (ID=-, field=-), `HASIL: PASS (kriteria: selisih < 1e-9)`.
  - `g++ ... tools/sensitivity.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/sensitivity && ./tools/sensitivity` -> EXIT:0. Baseline top-5: UMKM002,UMKM011,UMKM008,UMKM018,UMKM029. 0.40/0.60: 16/30 pindah, max shift 3 (UMKM009), rho 0.991991, top-5 berubah (UMKM016 masuk). 0.50/0.50: 0/30, rho 1.0 (kontrol). 0.60/0.40: 17/30 pindah, max shift 4 (UMKM019), rho 0.987097, top-5 berubah (UMKM019 masuk).
  - Regresi: `test_validation`, `test_stack`, `test_integration`, `test_m1`, `test_m2`, `test_linked_list`, `test_sort_search` -> masing-masing EXIT:0 `ALL TESTS PASSED`.
  - `bash tests/e2e_menu.sh` -> EXIT:0 `E2E MENU PASSED`.
- Hasil: semua lolos (ASan+UBSan). Output asli lengkap: `docs/validation_report.md` (dan log build disalin ringkas).
- Kendala: tidak ada. Bobot/formula aplikasi tidak diubah. Tidak ada git push / tidak lanjut tahap 12.

## Log tahap 12A
- File dibuat: `web/index.html`, `web/style.css`, `web/app.js`, `web/core.js` (logika murni, export K13/module.exports), `web/dataset.js` (embed `data/dataset_synthetic.csv`).
- Paritas: `tools/parity_cpp.cpp`, `tests/parity/vectors.json` (5 vektor), `tests/parity/run_parity.js`, `tests/parity/run_parity.sh`, `docs/TEST_PARITY.md`. `WEB_DEMO_URL.txt` = `PENDING_APPROVAL`.
- Fitur web: muat dataset 30, hitung M1/M2/S + ranking (Selection Sort manual JS, bukan `Array.sort`), tabel ranking 2 desimal, status non-VALID ditandai, pencarian ID/nama, form tambah record (validasi sama C++: ID huruf/angka/-/_, nama tanpa koma/kutip, biaya/pendapatan nol dan negatif => INVALID), banner "Demo dengan data sintetis; implementasi utama C++17".
- Paritas (tol 1e-9): dataset_30_full PASS (30), single_valid_50 PASS (semua 50), negative_profit_and_growth PASS, mixed_invalid_incomplete PASS, tie_break_umkm003_umkm004 PASS (UMKM003 rank 17 sebelum UMKM004). `ALL PARITY TESTS PASSED`.
- Perintah (ASan+UBSan): `bash tests/parity/run_parity.sh` => EXIT:0 (BUILD PASS, RUN_CPP PASS, RUN_JS PASS). Regresi: `test_validation,test_stack,test_integration,test_m1,test_m2,test_linked_list,test_sort_search` => EXIT:0 `ALL TESTS PASSED`; `bash tests/e2e_menu.sh` => EXIT:0 `E2E MENU PASSED`.
- Catatan: demo web statis lokal, tanpa framework/CDN/jaringan; bukan pengganti C++17. GitHub Pages belum diaktifkan; URL belum ada; butuh persetujuan eksplisit semua anggota (`PUBLISH_BLOCKED` sampai izin). Tidak ada git push.

## Log tahap 12B
- Dibaca: `AGENTS.md`, `PROJECT_SPEC.md`, `PROGRESS.md`, `README.md`, `docs/*`, `12_dokumentasi_demo_audit.md`, `src/menu.h/.cpp`.
- Dibuat/diperbarui: `README.md` (rapi: ringkasan, struktur, build/run, tes/tools/paritas, ringkasan algoritma RPS, batasan, PUBLISH_BLOCKED). `docs/USER_GUIDE.md` (menu 0-12 + contoh keluaran nyata). `docs/AUDIT.md` (checklist kepatuhan + bukti perintah/output). `docs/SUBMISSION_CHECKLIST.md`. `tools/make_source_zip.sh` (git archive HEAD -> /tmp zip). `.gitignore` ditambah `*.zip`.
- Audit (bukti aktual):
  - `g++ --version | head -n 2` => `g++ (Ubuntu 13.3.0-6ubuntu2~24.04) 13.3.0`.
  - `grep -rn "std::sort\|std::find\|std::list\|std::stack" src/` => hanya komentar `src/sort_search.h:11,15` (tanpa pemanggilan) PASS.
  - `find . -name '*.py' -not -path './.git/*'` => (kosong) PASS.
  - Dataset: `wc -l data/dataset_synthetic.csv` => 31 (1 header + 30 data); meta rows=30 seed=['42'] origin=['SYNTHETIC'] status=['VALID'] PASS.
  - Secret grep (pola ghp_/github_pat_/AKIA/private key/assignment literal api_key/secret/password/token, exclude .git & AUDIT.md) => NONE_FOUND PASS.
  - `git ls-files` pola binary/.tmp/umkm_saved.csv/.zip => NONE_FOUND. `git check-ignore -v K13_UAS_Praktik_SourceCode.zip data/umkm_saved.csv data/umkm_saved.csv.tmp tools/parity_cpp` => terabaikan PASS.
  - Bobot/formula diverifikasi (grep): M1 0.50/0.30/0.20, M2 0.50/0.30/0.20, S=0.50*M1+0.50*M2 (tidak berubah) PASS.
  - Web: tanpa http/fetch/XMLHttpRequest (NONE_FOUND); banner "Demo dengan data sintetis; implementasi utama C++17" ada PASS. `WEB_DEMO_URL.txt` = `PENDING_APPROVAL`.
- Regresi (ASan+UBSan, root repo, 2026-12-17): `test_linked_list, test_sort_search, test_m1, test_m2, test_validation, test_stack, test_integration` => masing-masing EXIT 0 `ALL TESTS PASSED`. `bash tests/e2e_menu.sh` => EXIT 0 `E2E MENU PASSED`. `tools/validate_independent` => EXIT 0 `HASIL: PASS (kriteria: selisih < 1e-9)`, selisih terbesar 0.000000000. `tools/sensitivity` => EXIT 0 (rho 0.991991/1.0/0.987097). `bash tests/parity/run_parity.sh` => EXIT 0, 5/5 PASS, `ALL PARITY TESTS PASSED`.
- ZIP sumber: `bash tools/make_source_zip.sh /tmp/K13_UAS_Praktik_SourceCode.zip` => `unzip -l` 83 files (termasuk src/tests/tools/web/docs, TANPA binary/.tmp/data/umkm_saved.csv). ZIP di /tmp (tidak di-commit).
- Status publish: **PUBLISH_BLOCKED** (belum ada persetujuan eksplisit semua anggota). Tidak git push, tidak buat repo public, tidak aktifkan GitHub Pages. URL tidak diarang.
- Catatan riwayat model (jujur, dari PROGRESS): FULL STOP limit Big Pickle (2 akun) 2026-12-15/16; 1 prompt sempat terkirim dengan model bukan Big Pickle (Copilot) -> Forbidden, tanpa perubahan file; dilanjutkan dengan Big Pickle. Tidak ada billing/upgrade.

## Log tahap 12C — perbaikan bug demo web (dataset tidak termuat)
- Dibaca: `AGENTS.md`, `PROGRESS.md`, `web/dataset.js`, `web/app.js`, `web/core.js`, `tests/parity/run_parity.sh`, `tests/parity/run_parity.js`, `docs/TEST_PARITY.md`. Source C++ di `src/` TIDAK diubah.
- Masalah jujur: sebelum perbaikan ini halaman web **belum pernah diuji dengan benar memuat `dataset.js`**; tes paritas hanya membaca `data/dataset_synthetic.csv` lewat Node, bukan `web/dataset.js`. Bug diketahui saat demo dibuka di browser: tampil "Total record: 0" karena `web/dataset.js` memakai `const DATASET_CSV` (variabel lokal) sedangkan `web/app.js` membaca `window.DATASET_CSV`. Selain itu, `renderRanking()` dipanggil setelah `loadDataset()` pada `DOMContentLoaded` sehingga pesan gagal muat bisa tertimpa status "Total record: 0".
- Diubah: `web/dataset.js` (`const DATASET_CSV =` -> `window.DATASET_CSV =`, isi CSV tidak diubah); `web/app.js` (cek `typeof window.DATASET_CSV !== 'string' || trim(...) === ''`, pesan "Dataset tidak termuat (dataset.js tidak ditemukan).", `loadDataset()` mengembalikan boolean, `renderRanking()` hanya dipanggil setelah muat berhasil, termasuk pada handler tombol Muat).
- Dibuat: `tests/parity/check_web_dataset.js` (Node murni, modul `vm`, objek `window` kosong; cek tipe string, parse `K.parseCsv` = 30 record, rank1 UMKM002 dengan S 93.77 toleransi 0.005; exit non-zero bila gagal). `tests/parity/run_parity.sh` ditambah pemanggilan tes tersebut. `docs/TEST_PARITY.md` dan `PROGRESS.md` diperbarui dengan penjelasan dan output asli.
- Perintah dijalankan: `bash tests/parity/run_parity.sh` (dari root repo). Hasil: EXIT 0, BUILD PASS, RUN_CPP PASS, RUN_JS PASS (`ALL PARITY TESTS PASSED`), CHECK_WEB_DATASET PASS.
- Output asli (bagian penutup, lengkap juga tercatat di `docs/TEST_PARITY.md`):
```text
=== RUN parity JS (Node) ===
PASS: dataset_30_full (ranked=30, note='Skor dihitung untuk 30 record VALID')
  top1: UMKM002 M1=99.827586 M2=87.706500 S=93.767043
  top2: UMKM011 M1=87.143505 M2=50.828719 S=68.986112
  top3: UMKM008 M1=62.019051 M2=68.809402 S=65.414226
PASS: single_valid_50 (ranked=1, note='Skor dihitung untuk 1 record VALID')
  top1: ONLY1 M1=50.000000 M2=50.000000 S=50.000000
PASS: negative_profit_and_growth (ranked=3, note='Skor dihitung untuk 3 record VALID')
  top1: A M1=100.000000 M2=100.000000 S=100.000000
  top2: B M1=58.333333 M2=35.250000 S=46.791667
  top3: C M1=0.000000 M2=0.000000 S=0.000000
PASS: mixed_invalid_incomplete (ranked=2, note='Skor dihitung untuk 2 record VALID')
  top1: V1 M1=30.000000 M2=75.000000 S=52.500000
  top2: V2 M1=70.000000 M2=25.000000 S=47.500000
PASS: tie_break_umkm003_umkm004 (ranked=30, note='Skor dihitung untuk 30 record VALID')
  top1: UMKM002 M1=99.827586 M2=87.706500 S=93.767043
  top2: UMKM011 M1=87.143505 M2=50.828719 S=68.986112
  top3: UMKM008 M1=62.019051 M2=68.809402 S=65.414226
ALL PARITY TESTS PASSED
RUN_JS: PASS
=== RUN check_web_dataset (Node, window.DATASET_CSV) ===
PASS: web/dataset.js memuat window.DATASET_CSV, 30 record, rank1 UMKM002 S=93.767043
CHECK_WEB_DATASET: PASS
```
- Status: `PASS` (semua tahap `run_parity.sh`). Belum selesai: uji manual di browser setelah perbaikan tidak dilakukan di sesi ini (yang dibuktikan adalah tes `vm` Node yang memuat `web/dataset.js` + `web/core.js`). Tidak ada git push, publish, Pages, atau lanjut tahap lain. Model: Big Pickle via OpenCode; tidak ada FULL STOP/billing.
