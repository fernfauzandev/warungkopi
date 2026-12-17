# AUDIT — K13 Pengelolaan Kinerja UMKM

Tanggal audit: 2026-12-17 (tahap 12B, Big Pickle via OpenCode)
Ruang lingkup: audit statik + bukti perintah/output aktual. Tidak ada publish/push/Pages.

## Ringkasan

| Butir | Status | Bukti singkat |
|---|---|---|
| C++17, standard library saja (build g++) | PASS | `g++ --version` + seluruh build/test/paritas dengan `-std=c++17` lulus |
| Tidak ada `std::sort/std::find/std::list/std::stack` di `src/` | PASS | grep pada `src/` hanya menemukan komentar "tanpa std::..." (bukan pemanggilan) |
| Python bukan implementasi utama | PASS | tidak ada `.py` di repo (kecuali tidak ada sama sekali); implementasi/tes/tools utama C++17 + demo web JS statis |
| Dataset sintetis tepat 30 record, seed 42 | PASS | 31 baris (1 header + 30 data), seed=42, origin=SYNTHETIC, semua VALID |
| Tidak ada token/kunci/rahasia | PASS | grep pola secret tidak menemukan kecocokan (kecuali dokumen audit ini sendiri dikecualikan); tidak ada file kredensial |
| Tidak ada binary/.tmp/umkm_saved.csv di git | PASS | `git ls-files` bersih dari pola terlarang; `git status` bersih dari binary/.tmp/saved csv |
| Hanya Big Pickle dipakai (riwayat jujur) | PASS (dengan catatan) | Log PROGRESS mencatat FULL STOP limit Big Pickle & 1 prompt salah model (Copilot, ditolak Forbidden, tanpa perubahan file); tidak ada ganti model untuk melanjutkan kerja |
| Bobot/formula tidak berubah | PASS | M1 0.50/0.30/0.20, M2 0.50/0.30/0.20, S=0.50*M1+0.50*M2 (sesuai src & spec) |
| Build/test/paritas/e2e regresi | PASS | semua tes + e2e + validate_independent + sensitivity + parity lulus (ASan+UBSan) |
| Publikasi/Pages | PUBLISH_BLOCKED | tidak ada izin eksplisit seluruh anggota; `WEB_DEMO_URL.txt=PENDING_APPROVAL`; tidak push/tidak aktifkan Pages |

## Bukti per butir

### 1) C++17 / compiler
Perintah: `g++ --version | head -n 2`
```text
g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
Copyright (C) 2023 Free Software Foundation, Inc.
```

### 2) Larangan std::sort/std::find/std::list/std::stack di src/
Perintah: `grep -rn "std::sort\|std::find\|std::list\|std::stack" src/ || echo 'NONE_FOUND'`
```text
src/sort_search.h:11:// Linear Search manual (tanpa std::find)
src/sort_search.h:15:// Selection Sort manual (tanpa std::sort)
```
Catatan: hasil adalah baris komentar penanda "manual (tanpa std::sort/std::find)" di `src/sort_search.h`, bukan pemanggilan API terlarang.

### 3) Python bukan implementasi utama
Perintah: `find . -name '*.py' -not -path './.git/*' | sort`
```text
(tidak ada file .py)
```

### 4) Dataset sintetis tepat 30 record, seed 42
Perintah: `wc -l data/dataset_synthetic.csv` + pemeriksaan isi
```text
31 data/dataset_synthetic.csv
---
30 data_rows
```
```text
rows= 30
seed= ['42']
origin= ['SYNTHETIC']
status= ['VALID']
```

### 5) Tidak ada token/kunci/rahasia
Perintah: `grep -rniE "(ghp_|github_pat_|AKIA...|BEGIN PRIVATE KEY|api_key/secret/password/token assignment literal)" --exclude-dir=.git --exclude='AUDIT.md' . || echo 'NONE_FOUND'`
```text
NONE_FOUND
```

### 6) Tidak ada binary/.tmp/umkm_saved.csv di git
Perintah: `git ls-files | grep -E '(\.o$|\.exe$|^app$|^generate_data$|^test_|^tools/validate_independent$|^tools/sensitivity$|^tools/parity_cpp$|\.tmp$|umkm_saved\.csv$|\.zip$)' || echo 'NONE_FOUND'`
```text
NONE_FOUND
```
Perintah: `git status --short`
```text
 M .gitignore
?? docs/USER_GUIDE.md
?? tools/make_source_zip.sh
```
Perintah: `git check-ignore -v K13_UAS_Praktik_SourceCode.zip data/umkm_saved.csv data/umkm_saved.csv.tmp tools/parity_cpp || true`
```text
.gitignore:42:*.zip	K13_UAS_Praktik_SourceCode.zip
.gitignore:11:/data/umkm_saved.csv	data/umkm_saved.csv
.gitignore:36:/data/*_saved.csv.tmp	data/umkm_saved.csv.tmp
```

### 7) Hanya Big Pickle dipakai (catatan jujur dari PROGRESS.md)
- FULL STOP 2026-12-15 dan 2026-12-16: Big Pickle "Free usage exceeded" / batas pesan gratis harian (dua akun). Tidak subscribe/billing, tidak ganti model. Lanjut setelah limit pulih.
- 2026-12-16: satu prompt sempat terkirim dengan model bukan Big Pickle (via GitHub Copilot) -> ditolak layanan (Forbidden), **tidak ada file berubah**. Prompt dikirim ulang dengan Big Pickle.
- Akun GitHub diganti atas izin dosen (grup kelas) karena limit; OpenCode diperbarui ke v2. Tidak ada tindakan berbiaya.
(Bukti sumber: `PROGRESS.md` bagian "Catatan penting".)

### 8) Bobot/formula tidak berubah
Perintah: grep konstanta bobot
```text
7:    // 0.50 + 0.30 + 0.20 harus tepat 100% (1.0); toleransi kecil untuk aritmetik desimal.
70:            cur->data.skorM1 = M1_WEIGHT_JUMLAH_PENJUALAN * sJual
71:                             + M1_WEIGHT_PERTUMBUHAN * sTumbuh
72:                             + M1_WEIGHT_FREKUENSI * sFreq;
```
```text
6:    // 0.50 + 0.30 + 0.20 harus tepat 100% (1.0); toleransi kecil untuk aritmetik desimal.
67:            cur->data.skorM2 = M2_WEIGHT_KEUNTUNGAN_BERSIH * sUntung
68:                             + M2_WEIGHT_EFISIENSI_BIAYA * sEf
69:                             + M2_WEIGHT_MARGIN * sMargin;
```
```text
19:            cur->data.skorAkhir = 0.50 * cur->data.skorM1 + 0.50 * cur->data.skorM2;
74:                      << std::setw(10) << c.skorAkhir
```

### 9) Demo web statis (tanpa eksternal/CDN) + banner
Perintah: grep referensi eksternal pada web/
```text
NONE_FOUND
```
Perintah: grep banner
```text
13:    <p class="banner"><strong>Demo dengan data sintetis; implementasi utama C++17.</strong> Demo web statis ini (HTML/CSS/JS) mencerminkan rumus C++17 untuk uji parity. Bukan backend C++ dan bukan data nyata.</p>
```

### 10) Status URL demo
Perintah: `cat WEB_DEMO_URL.txt`
```text
PENDING_APPROVAL
```

## Bukti regresi (perintah + hasil aktual, 2026-12-17)

Semua dijalankan dari root repo, `-std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined`.

| Perintah | Hasil |
|---|---|
| `tests/test_linked_list` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `tests/test_sort_search` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `tests/test_m1` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `tests/test_m2` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `tests/test_validation` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `tests/test_stack` | PASS (EXIT 0, `ALL TESTS PASSED`, termasuk round-trip presisi) |
| `tests/test_integration` | PASS (EXIT 0, `ALL TESTS PASSED`) |
| `bash tests/e2e_menu.sh` | PASS (EXIT 0, `E2E MENU PASSED`) |
| `tools/validate_independent` | PASS (EXIT 0, 30 VALID, selisih terbesar 0.000000000, `HASIL: PASS (kriteria: selisih < 1e-9)`) |
| `tools/sensitivity` | PASS (EXIT 0, skenario 0.40/0.60,0.50/0.50,0.60/0.40; rho 0.991991/1.0/0.987097; baseline top-5 UMKM002,UMKM011,UMKM008,UMKM018,UMKM029) |
| `bash tests/parity/run_parity.sh` | PASS (EXIT 0, 5/5 vektor PASS, `ALL PARITY TESTS PASSED`) |

Detail output parity: `docs/TEST_PARITY.md`. Detail testing: `docs/testing_report.md`. Detail validasi: `docs/validation_report.md`.

## Ketidakpatuhan / item terbuka
- **Publikasi**: PUBLISH_BLOCKED / DEPLOY_BLOCKED (belum ada persetujuan eksplisit seluruh anggota; Pages belum diaktifkan; URL belum diverifikasi). Bukan kegagalan teknis kode.
- Tidak ada ketidakpatuhan teknis yang ditemukan pada butir kode/data/tes di atas.
