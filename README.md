# warungkopi — K13 Pengelolaan Kinerja UMKM

Proyek UAS (K13 — Pengelolaan Kinerja UMKM). Implementasi utama: C++17 (console), standard library saja.

## Struktur
- `tools/generate_data.cpp` — generator dataset sintetis (30 record, seed 42)
- `data/dataset_synthetic.csv` — dataset sumber (read-only)
- `data/test_fixtures/` — fixture uji terpisah (invalid/malformed/duplikat)
- `src/` — source modul (`umkm.h`, `umkm.cpp`)
- `tests/` — test (tanpa framework eksternal)
- `docs/` — desain & data dictionary

## Build & run

Jalankan semua perintah dari **root repo** (`/workspaces/warungkopi`).

### Generator data
```bash
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
./generate_data
```

### Test tahap 04 (linked list + CSV transaksional) dengan sanitizers
```bash
g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -g \
  tests/test_linked_list.cpp src/umkm.cpp -o test_linked_list
./test_linked_list
```

Catatan:
- Jangan pakai `-DNDEBUG` saat build test (tes memakai makro `CHECK` sendiri, bukan `assert`).
- Binary hasil kompilasi tidak disertakan di repo (lihat `.gitignore`).

## Build & run (tahap 05 — uji sort/search/call stack)

Dari root repo:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -g tests/test_sort_search.cpp src/umkm.cpp src/sort_search.cpp src/ranking.cpp -o test_sort_search
./test_sort_search
```

Catatan: `computeAllScores()` masih STUB (M1/M2/S di tahap 06–08); tes memakai skor manual. Tanpa `std::sort`/`std::find`.
