# PROGRESS.md — K13 Pengelolaan Kinerja UMKM

## Status umum
- Tahap aktif: 02 (Desain IPO & Flowchart) — selesai, menunggu instruksi tahap 03
- Model/Provider: Big Pickle via OpenCode (satu-satunya yang dipakai)
- Biaya: $0 (gratis). Tidak ada billing/upgrade.
- Last update: 2026-12-15

## Ringkasan tahap (01–12)

| # | Tahap | Status | Bukti singkat |
|---|---|---|---|
| 01 | Analisis kebutuhan & spesifikasi | DONE | `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md` dibuat. Sumber: `01_analisis_spesifikasi.md` (spec K13) dibaca. Dokumen pembagian kelompok & workbook data dictionary: TIDAK DITEMUKAN di workspace (lihat Catatan). |
| 02 | Desain IPO & flowchart | DONE | `docs/design.md` dibuat (IPO umum+per modul M1/M2, struktur `Candidate`/`Node` singly linked list, pointer, menu, validasi/error handling, tie-break ranking, pseudocode, 6 flowchart Mermaid, analisis kompleksitas). Tidak ada source code aplikasi. |
| 03 | Generator 30 data sintetis (C++17) | TODO | Belum dikerjakan. |
| 04 | Pointer + Linked List manual + CRUD | TODO | Belum dikerjakan. |
| 05 | Sort + Search manual + Call Stack | TODO | Belum dikerjakan. |
| 06 | Implementasi M1 (Penjualan) | TODO | Belum dikerjakan. |
| 07 | Implementasi M2 (Keuangan) | TODO | Belum dikerjakan. |
| 08 | Integrasi menu + ranking | TODO | Belum dikerjakan. |
| 09 | Stack LIFO manual + file handling | TODO | Belum dikerjakan. |
| 10 | Pengujian | TODO | Belum dikerjakan. |
| 11 | Validasi & sensitivitas | TODO | Belum dikerjakan. |
| 12 | Dokumentasi, demo web, audit/publikasi | TODO | Belum dikerjakan. |

## Catatan penting
- **Sumber yang tersedia:** `00_README.md`, `01_analisis_spesifikasi.md` s.d. `12_dokumentasi_demo_audit.md` (prompt pack), `PROJECT_SPEC.md`, `AGENTS.md`. Tidak ada file workbook data dictionary (.xlsx/.csv) maupun dokumen pembagian kelompok terpisah di workspace.
- **Tindakan:** Spesifikasi K13 (modul, indikator, bobot, formula, catatan domain) disalin apa adanya dari `01_analisis_spesifikasi.md`. Tidak ada pengubahan bobot/formula.
- **Revisi PROJECT_SPEC.md setelah review (sebelum tahap 02):** (1) field M2 diperjelas: `pendapatan` & `totalBiaya` sebagai field sumber; `keuntunganBersih/efisiensiBiaya/marginKeuntungan` dihitung; `totalBiaya==0` atau `pendapatan==0` => `INVALID`+catatan; (2) tie-break ranking ditetapkan (S desc, M1 desc, ID asc); (3) struktur data diperjelas ke singly linked list (`head`, `next`, tanpa `prev`) dengan `struct Candidate` dan `struct Node`; (4) pemisahan file: `data/dataset_synthetic.csv` sumber read-only (dari `tools/generate_data.cpp`), Simpan ke `data/umkm_saved.csv`, Muat prioritas `umkm_saved.csv` lalu fallback `dataset_synthetic.csv`; (5) typo "diarang"->"dikarang". 
- **FULL STOP:** tidak terjadi.
- **Publikasi:** belum diminta; belum ada persetujuan publikasi. Status: `PUBLISH_BLOCKED` (belum ada izin eksplisit seluruh anggota).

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

## Kendala terbuka
- Dokumen sumber pembagian kelompok & workbook data dictionary tidak tersedia di workspace; perlu disuplai pengguna untuk verifikasi silang formal.
