#!/usr/bin/env bash
# Uji end-to-end menu K13 dengan input terpipa. Dijalankan dari root repo.
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT" || exit 1

FAILED=0
TMP="$(mktemp -d)"
SAVED_BACKUP=""

cleanup() {
    rm -f "$ROOT/data/umkm_saved.csv"
    if [ -n "$SAVED_BACKUP" ] && [ -f "$SAVED_BACKUP" ]; then
        cp "$SAVED_BACKUP" "$ROOT/data/umkm_saved.csv"
    fi
    rm -f "$ROOT/app"
    rm -rf "$TMP"
}
trap cleanup EXIT

# Pastikan 30 record dataset sumber yang dimuat, bukan file simpanan lama.
if [ -f data/umkm_saved.csv ]; then
    SAVED_BACKUP="$TMP/umkm_saved.csv.bak"
    cp data/umkm_saved.csv "$SAVED_BACKUP"
fi
rm -f data/umkm_saved.csv

check() {
    local desc="$1" pattern="$2" file="$3"
    if grep -qF -- "$pattern" "$file"; then
        echo "PASS: $desc"
    else
        echo "FAIL: $desc (tidak ditemukan: $pattern)"
        FAILED=1
    fi
}

if ! g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined src/*.cpp -o app; then
    echo "FAIL: build app"
    exit 1
fi
echo "PASS: build app"

./app > "$TMP/main.out" 2> "$TMP/main.err" <<'INPUT'
3
8
9
10
11
7
id
UMKM002
4
E2E999
E2ETest
10
1
2
100
50
7
nama
E2ETest
5
E2E999
E2ETest
20
2
3
200
60
7
id
E2E999
6
E2E999
x
99
3
0
INPUT

APP_RC=$?
if [ "$APP_RC" -eq 0 ]; then
    echo "PASS: app keluar dengan exit 0"
else
    echo "FAIL: app keluar dengan exit 0 (rc=$APP_RC)"
    FAILED=1
fi
check "muat 30 record dataset" "Muat berhasil: 30 record dari data/dataset_synthetic.csv" "$TMP/main.out"
check "tampil semua data" "UMKM001" "$TMP/main.out"
check "hitung skor nyata" "Skor dihitung untuk 30 record VALID" "$TMP/main.out"
check "tabel komponen skor" "M1" "$TMP/main.out"
check "ranking peringkat 1 UMKM002" "UMKM002" "$TMP/main.out"
check "riwayat belum tersedia" "Riwayat aksi belum tersedia, diimplementasikan di tahap 09" "$TMP/main.out"
check "undo belum tersedia" "Undo belum tersedia, diimplementasikan di tahap 09" "$TMP/main.out"
check "cari berdasarkan ID" "Data ditemukan" "$TMP/main.out"
check "tambah data" "Data berhasil ditambah" "$TMP/main.out"
check "cari berdasarkan nama" "E2ETest" "$TMP/main.out"
check "ubah data" "Data berhasil diubah" "$TMP/main.out"
check "hapus data" "Data berhasil dihapus" "$TMP/main.out"
check "input non-angka ditolak" "Pilihan tidak valid. Masukkan angka 0..12." "$TMP/main.out"
check "keluar lewat menu 0" "Keluar dari aplikasi." "$TMP/main.out"

# EOF tanpa pilihan 0 harus keluar rapi (tanpa infinite loop).
printf '3\n' | ./app > "$TMP/eof.out" 2>&1
check "EOF keluar dengan rapi" "EOF terdeteksi. Keluar dari menu." "$TMP/eof.out"

if [ -s "$TMP/main.err" ]; then
    echo "INFO: stderr aplikasi (baris pertama):"
    head -n 3 "$TMP/main.err"
fi

if [ "$FAILED" -eq 0 ]; then
    echo "E2E MENU PASSED"
else
    echo "E2E MENU FAILED"
fi
exit "$FAILED"
