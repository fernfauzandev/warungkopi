# AGENTS.md — Aturan Kerja OpenCode (K13 Pengelolaan Kinerja UMKM)

## Batas mutlak
- **Satu-satunya AI yang diizinkan:** Big Pickle melalui OpenCode. Dilarang menggunakan/menyarankan/mengonfigurasi provider/model AI lain, fallback, atau auto-switch.
- **FULL STOP** jika Big Pickle mencapai limit/kuota, rate limit, tidak tersedia, meminta upgrade/pembayaran/API key berbayar, atau akses gratis tidak dapat dipastikan. Saat FULL STOP: jangan retry berulang, jangan ganti model, jangan buat akun/layanan baru, jangan aktifkan billing, jangan masukkan kartu, jangan tindakan berbiaya.
- Saat FULL STOP: simpan progres lokal, catat tahap terakhir & alasan di `PROGRESS.md`, laporkan ke pengguna, jangan lanjut inferensi sampai pengguna minta eksplisit dan Big Pickle gratis tersedia kembali.
- Codespaces hanya dalam kuota gratis. Jika kuota habis/indikasi biaya: FULL STOP.
- Jangan menaruh token, password, API key, secret, atau kredensial di source code, konfigurasi, README, commit, atau repository.

## Ruang lingkup proyek
- Kelompok: **K13 — Pengelolaan Kinerja UMKM**.
- Implementasi utama: **C++17** (console/menu teks), compiler `g++`, standard library saja. Python bukan implementasi/generator/validator utama.
- Dataset sintetis: **tepat 30 record**, seluruhnya fiktif, seed default `42`, reproducible.
- Demo web (`web/`) adalah antarmuka uji HTML/CSS/JS; GitHub Pages tidak menjalankan binary C++. C++17 adalah dasar penilaian algoritma.

## Materi RPS wajib (terintegrasi, bukan pajangan)
- Sorting manual (mis. Selection Sort) — dilarang `std::sort` sebagai pengganti.
- Searching manual (mis. Linear Search) — dilarang `std::find` sebagai pengganti.
- Pointer (digunakan bermakna dalam operasi data).
- Linked List manual — dilarang `std::list`.
- Stack LIFO manual — dilarang `std::stack`.
- Call Stack (pemanggilan fungsi bertingkat yang dapat dijelaskan).

## Aturan data & perhitungan
- Status record: `VALID`, `DATA_INCOMPLETE`, `INVALID`. Hanya `VALID` yang dihitung dan masuk ranking.
- Kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan 0). Nilai di luar rentang = `INVALID`.
- Simpan presisi internal; tampilkan skor 2 desimal. Jangan bulatkan indikator sebelum agregasi.
- Normalisasi min–maks di antara 30 record dalam satu dataset/skenario yang sama.
- Jika `max == min` pada indikator: skor 50 untuk semua record pada indikator itu dan jelaskan.
- Formula/bobot/rubrik adalah rancangan simulasi UAS (data dictionary), bukan kebijakan resmi/bukti empiris.

## Cara kerja per tahap
- Kerjakan **satu prompt per tahap** sesuai urutan 01–12. Jangan lompat/lakukan semua sekaligus.
- Baca file proyek sebelum mengubah. Jangan timpa pekerjaan tanpa memeriksa.
- Baca hanya file yang relevan; jangan cetak seluruh source/dataset ke percakapan.
- Ubah hanya file yang diperlukan untuk tahap aktif.
- Jangan mengarang hasil build/test. Catat `PASS`, `FAIL`, atau `NOT RUN` dengan bukti.
- Setelah tahap selesai: perbarui `PROGRESS.md`, laporkan file dibuat/diubah, perintah dijalankan, hasil aktual, masalah belum selesai.
- Jangan `git push` dan jangan lanjut ke tahap berikutnya tanpa instruksi eksplisit pengguna.
- Jangan commit/push/publikasi tanpa persetujuan eksplisit pengguna; sebelum push pastikan tidak ada secret/data pribadi.

## Publikasi (hanya saat diinstruksikan & diizinkan)
- Perlu persetujuan eksplisit seluruh anggota kelompok (sesuai arahan dosen) sebelum repo dibuat/diubah public atau GitHub Pages diaktifkan.
- Jika belum ada izin: jangan push ke repo publik, jangan aktifkan Pages, catat `PUBLISH_BLOCKED` di `PROGRESS.md`.
- `WEB_DEMO_URL.txt` hanya berisi URL yang sudah diuji tanpa login; jika belum, catat `DEPLOY_BLOCKED`/`NOT VERIFIED`.
