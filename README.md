# warungkopi — K13 Pengelolaan Kinerja UMKM

Proyek UAS (K13 — Pengelolaan Kinerja UMKM). Implementasi utama: C++17 (console), standard library saja.

## Struktur
- `tools/generate_data.cpp` — generator dataset sintetis (30 record, seed 42)
- `data/dataset_synthetic.csv` — dataset sumber (read-only)
- `data/umkm_saved.csv` — file simpanan aplikasi (diabaikan git, dibuat saat menu Simpan)
- `data/test_fixtures/` — fixture uji terpisah (invalid/malformed/duplikat)
- `src/` — modul: `umkm` (linked list + CSV + validasi), `sort_search`, `scoring`, `m1`, `m2`, `ranking`, `menu`, `main`
- `tests/` — test dan skrip e2e (tanpa framework eksternal)
- `docs/` — desain, data dictionary, dan catatan metode

## Build & jalankan aplikasi

Jalankan semua perintah dari **root repo**.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/*.cpp -o app
./app
```

Aplikasi memuat `data/umkm_saved.csv` bila ada; jika tidak ada, fallback ke `data/dataset_synthetic.csv`.
Menu: Muat, Muat ulang sumber, Tampil semua, Tambah, Ubah, Hapus, Cari (ID/Nama), Hitung skor, Ranking, Riwayat, Undo, Simpan, Keluar.
Skor akhir `S = 0.50*M1 + 0.50*M2` dihitung untuk record `VALID`; ranking memakai Selection Sort manual dengan tie-break S desc, M1 desc, ID asc.

## Generator data

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
./generate_data
```

## Menjalankan tes

Semua tes memakai makro `CHECK` (bukan `assert`); jangan pakai `-DNDEBUG`.

```bash
# Integrasi (ranking + input aman)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_integration.cpp src/history_stack.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp src/sort_search.cpp src/menu.cpp -o test_integration
./test_integration

# Stack LIFO + undo + file handling
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_stack.cpp src/history_stack.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp -o test_stack
./test_stack

# Modul M1 / M2
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_m1.cpp src/m1.cpp src/scoring.cpp src/umkm.cpp -o test_m1 && ./test_m1
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_m2.cpp src/m2.cpp src/scoring.cpp src/umkm.cpp -o test_m2 && ./test_m2

# Validasi / pengujian (tahap 10)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_validation.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/menu.cpp src/history_stack.cpp -o test_validation
./test_validation

# Regresi linked list + sort/search
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list && ./test_linked_list
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp -o test_sort_search
./test_sort_search
```

## Uji end-to-end menu

```bash
chmod +x tests/e2e_menu.sh
tests/e2e_menu.sh
```

## Validasi independen & sensitivitas (tahap 11)

```bash
# Validasi independen (hitung ulang M1/M2/S tanpa modul m1/m2/scoring; bandingkan dengan computeAllScores aplikasi)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined   tools/validate_independent.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/validate_independent
./tools/validate_independent

# Sensitivitas bobot WHAT-IF (tidak mengubah aplikasi/bobot baseline)
g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined   tools/sensitivity.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp -o tools/sensitivity
./tools/sensitivity
```

Skrip membangun `app`, menjalankan menu dengan input terpipa, memeriksa keluaran dengan `grep`, mencetak PASS/FAIL per langkah, lalu membersihkan `app` dan `data/umkm_saved.csv` sementara.

## Demo web (tahap 12A) + parity

```bash
# paritas C++ vs JS (5 vektor, toleransi 1e-9)
bash tests/parity/run_parity.sh
```

Demo web statis: buka `web/index.html` secara lokal (`web/dataset.js` + `web/core.js` + `web/app.js`, tanpa framework/CDN/jaringan). Banner: "Demo dengan data sintetis; implementasi utama C++17". URL GitHub Pages: `WEB_DEMO_URL.txt` (saat ini `PENDING_APPROVAL`; belum publish, butuh persetujuan eksplisit semua anggota).

Catatan:
- Binary hasil kompilasi tidak disertakan di repo (lihat `.gitignore`).
- Dilarang `std::sort`/`std::find`/`std::list`/`std::stack` sebagai pengganti implementasi manual.
- Simpan CSV bersifat atomik (`data/umkm_saved.csv.tmp` lalu rename) dan memeriksa error tulis; `.tmp` diabaikan git.
- Riwayat aksi memakai Stack LIFO manual (array, maks 100). Stack dikosongkan saat muat sukses; muat gagal tidak mengubah stack/data aktif.
