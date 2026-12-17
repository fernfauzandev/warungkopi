# warungkopi — K13 Pengelolaan Kinerja UMKM

Proyek UAS (K13 — Pengelolaan Kinerja UMKM). Implementasi utama: **C++17 console/menu teks** (standard library saja, compiler `g++`). Demo web statis (`web/`) adalah pelengkap uji/paritas; bukan pengganti C++17.

## Ringkasan
- Dataset sintetis: **tepat 30 record** (`data/dataset_synthetic.csv`, seed 42, fiktif).
- Modul: M1 (Penjualan) + M2 (Keuangan), skor akhir `S = 0.50*M1 + 0.50*M2`.
- Status record: `VALID`, `DATA_INCOMPLETE`, `INVALID` (hanya `VALID` dihitung/masuk ranking).
- Status publikasi: **PUBLISH_BLOCKED** (belum ada persetujuan eksplisit seluruh anggota; jangan publish/Pages tanpa izin).

## Struktur folder
- `src/` — implementasi C++17: `umkm` (struct/linked list/CSV/validasi), `scoring`, `m1`, `m2`, `ranking`, `sort_search`, `history_stack`, `menu`, `main`.
- `data/dataset_synthetic.csv` — dataset sumber (read-only, 30 data).
- `data/umkm_saved.csv` — hasil simpan aplikasi (diabaikan git; dibuat saat menu Simpan).
- `data/test_fixtures/` — fixture uji (invalid/malformed/duplikat).
- `tests/` — tes C++ (makro `CHECK`) + `e2e_menu.sh` + `tests/parity/`.
- `tools/` — `generate_data.cpp`, `validate_independent.cpp`, `sensitivity.cpp`, `parity_cpp.cpp`, `make_source_zip.sh`.
- `web/` — demo web statis (HTML/CSS/JS) + `dataset.js`.
- `docs/` — desain, metode, pengujian, validasi, parity, panduan, audit.

## Build & jalankan aplikasi

Dari root repo:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/*.cpp -o app
./app
```

Muat otomatis: prioritas `data/umkm_saved.csv`, fallback `data/dataset_synthetic.csv`.
Menu 0-12: Muat, Muat ulang sumber, Tampil semua, Tambah, Ubah, Hapus, Cari (ID/Nama), Hitung skor, Ranking, Riwayat, Undo, Simpan, Keluar. Panduan: `docs/USER_GUIDE.md`.

## Generator data (reproducible)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
./generate_data
# hasil: data/dataset_synthetic.csv (30 record, seed 42)
```

## Menjalankan tes / tools / paritas

Semua perintah dari root repo. Tes memakai makro `CHECK` (jangan `-DNDEBUG`). Gunakan `-g -fsanitize=address,undefined` untuk verifikasi.

```bash
# Tes unit/integrasi (compile lalu run)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_linked_list.cpp src/umkm.cpp -o /tmp/test_linked_list && /tmp/test_linked_list
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o /tmp/test_sort_search && /tmp/test_sort_search
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m1.cpp src/umkm.cpp src/m1.cpp src/scoring.cpp -o /tmp/test_m1 && /tmp/test_m1
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_m2.cpp src/umkm.cpp src/m2.cpp src/m1.cpp src/scoring.cpp -o /tmp/test_m2 && /tmp/test_m2
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_validation.cpp src/umkm.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/ranking.cpp src/sort_search.cpp -o /tmp/test_validation && /tmp/test_validation
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o /tmp/test_stack && /tmp/test_stack
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tests/test_integration.cpp src/history_stack.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp src/sort_search.cpp src/menu.cpp -o /tmp/test_integration && /tmp/test_integration

# E2E menu
bash tests/e2e_menu.sh

# Tools (validasi independen + sensitivitas WHAT-IF)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tools/validate_independent.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o /tmp/validate_independent && /tmp/validate_independent
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined tools/sensitivity.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o /tmp/sensitivity && /tmp/sensitivity

# Paritas C++ vs JS (5 vektor, toleransi 1e-9)
bash tests/parity/run_parity.sh
```

## Ringkasan algoritma (materi RPS)
- **Selection Sort (manual)**: `selectionSortRanking()` di `src/sort_search.cpp` mengurutkan ranking desc (S desc, tie M1 desc, tie ID asc, EPS 1e-9). Tidak memakai `std::sort`.
- **Linear Search (manual)**: `linearSearchById/linearSearchByNama()` di `src/sort_search.cpp` menelusuri node satu per satu. Tidak memakai `std::find`.
- **Singly linked list (manual)**: `struct Node { Candidate data; Node* next; }` + `head/tail` di `src/umkm.h/.cpp`; CRUD insert/find/update/delete/traverse/clear dengan pointer. Tidak memakai `std::list`.
- **Stack LIFO (manual)**: `HistoryStack` array tetap + `top` di `src/history_stack.h/.cpp`; push/pop/peek/undo aksi ADD/EDIT/DELETE. Tidak memakai `std::stack`.
- **Call Stack**: rantai nyata `main -> runMenu -> (showScoreTable/showRanking/buildRanking) -> computeAllScores -> computeM1Scores/computeM2Scores -> normalizeBenefit`; call stack juga terlihat saat undo/load/save memanggil fungsi bertingkat.

## Batasan
- Data **sintetis** (30 record, seed 42), bukan data nyata/mahasiswa/warga/pelanggan.
- Formula/bobot/rubrik adalah rancangan simulasi UAS (data dictionary), bukan kebijakan resmi/bukti empiris.
- Demo web statis mencerminkan rumus C++17 untuk uji paritas; GitHub Pages tidak menjalankan binary C++.

## Status publikasi
- **PUBLISH_BLOCKED**: belum ada persetujuan eksplisit seluruh anggota kelompok untuk mempublikasikan repo/demo.
- URL demo: lihat `WEB_DEMO_URL.txt` (saat ini `PENDING_APPROVAL`; GitHub Pages belum diaktifkan).
- Jangan push/membuat repo public/mengaktifkan Pages tanpa izin eksplisit. Tidak ada token/secret di repo.
