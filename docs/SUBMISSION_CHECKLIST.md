# SUBMISSION_CHECKLIST — K13 Pengelolaan Kinerja UMKM

Status pengumpulan (per 2026-12-17). Item yang butuh izin/aksi manusia ditandai jelas.

| Item | Status | Keterangan |
|---|---|---|
| URL repository GitHub (publik) | PENDING_APPROVAL / PUBLISH_BLOCKED | Belum dipublikasikan. Butuh persetujuan eksplisit seluruh anggota kelompok. Jangan push/publish tanpa izin. URL repo tidak diisi karena belum ada publikasi terverifikasi. |
| `K13_UAS_Praktik_SourceCode.zip` | READY (lokal) | Dibuat oleh `tools/make_source_zip.sh` via `git archive HEAD` ke `/tmp/K13_UAS_Praktik_SourceCode.zip` (tidak di-commit; *.zip diabaikan). Isi diverifikasi (`unzip -l`). Harus dibuat ulang dari HEAD final sebelum submit. |
| `K13_UAS_Praktik_Laporan_Teknis.pdf` | NOT RUN / TODO | Belum dibuat di repo ini. Butuh konversi dari dokumen teknis (Markdown/dokumen kelompok) sesuai format dosen. |
| `K13_UAS_Praktik_Demonstrasi.mp4` | NOT RUN / TODO | Belum direkam. Menunggu persiapan demo & persetujuan anggota. |
| `WEB_DEMO_URL.txt` | PENDING_APPROVAL | Berisi `PENDING_APPROVAL` (bukan URL). GitHub Pages belum diaktifkan; URL hanya boleh diisi setelah deploy aktif & diuji tanpa login. |
| Pengisian Google Form | PENDING_APPROVAL | Menunggu URL repo/Pages dan artefak final yang valid. Jangan mengarang URL. |

## Yang menunggu persetujuan eksplisit semua anggota (wajib sebelum publish)
- Mengubah repository menjadi public / push ke remote publik.
- Mengaktifkan GitHub Pages dan memverifikasi URL.
- Mengirim URL repo/demo/formal submission.

## Artefak teknis yang sudah ada di repo (bukti)
- Source C++17: `src/`, `tools/`, `tests/`.
- Dataset sintetis: `data/dataset_synthetic.csv` (30 record, seed 42).
- Demo web statis: `web/` (+ `docs/TEST_PARITY.md`).
- Laporan: `docs/design.md`, `docs/m1_method.md`, `docs/m2_method.md`, `docs/testing_report.md`, `docs/validation_report.md`, `docs/TEST_PARITY.md`, `docs/USER_GUIDE.md`, `docs/AUDIT.md`.
- Bukti uji: semua tes/tools/paritas PASS (lihat `PROGRESS.md` dan `docs/AUDIT.md`).

## Catatan kepatuhan
- Tidak ada secret/token/kunci di repo.
- Tidak ada binary/.tmp/zip/`data/umkm_saved.csv` yang di-commit.
- Jangan mengaktifkan billing/upgrade; FULL STOP bila kuota/akses gratis habis.
