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
    rm -f "$ROOT/data/umkm_saved.csv.tmp"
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
rm -f data/umkm_saved.csv.tmp

check() {
    local desc="$1" pattern="$2" file="$3"
    if grep -qF -- "$pattern" "$file"; then
        echo "PASS: $desc"
    else
        echo "FAIL: $desc (tidak ditemukan: $pattern)"
        FAILED=1
    fi
}

check_line() {
    local desc="$1" pattern="$2" file="$3"
    if grep -E -- "$pattern" "$file" >/dev/null 2>&1; then
        echo "PASS: $desc"
    else
        echo "FAIL: $desc (pola tidak ditemukan: $pattern)"
        FAILED=1
    fi
}

if ! g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined src/*.cpp -o app; then
    echo "FAIL: build app"
    exit 1
fi
echo "PASS: build app"

# Skenario: load dataset -> hitung+ranking -> CRUD (ADD/EDIT/DELETE) -> Riwayat -> Undo DELETE/EDIT/ADD -> Undo kosong
# -> Simpan -> Muat -> cek muat saved -> keluar. Juga uji input non-angka dan EOF.
./app > "$TMP/main.out" 2> "$TMP/main.err" <<'INPUT'
3
8
9
4
E2E999
E2ETest
10
1
2
100
50
10
5
E2E999
E2ETestEdit
20
2
3
200
60
10
6
E2E999
10
11
7
id
E2E999
11
7
id
E2E999
11
7
id
E2E999
11
12
1
3
x
99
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
# Ranking: baris peringkat 1 harus memuat UMKM002 dan skor 93.77
check_line "ranking peringkat 1 UMKM002 skor 93.77" "^1[[:space:]]+UMKM002[[:space:]]+.*93\.77" "$TMP/main.out"
check "tambah data" "Data berhasil ditambah." "$TMP/main.out"
check "riwayat tampil ADD" "ADD" "$TMP/main.out"
check "riwayat tampil ID aksi" "E2E999" "$TMP/main.out"
check "ubah data" "Data berhasil diubah." "$TMP/main.out"
check "riwayat tampil EDIT" "EDIT" "$TMP/main.out"
check "hapus data" "Data berhasil dihapus." "$TMP/main.out"
check "riwayat tampil DELETE" "DELETE" "$TMP/main.out"
check "undo DELETE berhasil" "Undo berhasil: DELETE dibatalkan." "$TMP/main.out"
check "cari ID setelah undo delete ditemukan" "Data ditemukan:" "$TMP/main.out"
check "undo EDIT berhasil" "Undo berhasil: EDIT dibatalkan." "$TMP/main.out"
check "undo ADD berhasil" "Undo berhasil: ADD dibatalkan." "$TMP/main.out"
check "cari ID setelah undo add tidak ada" "Data tidak ditemukan." "$TMP/main.out"
check "undo saat kosong ditolak" "Riwayat kosong, tidak ada aksi yang bisa di-undo." "$TMP/main.out"
check "simpan ke umkm_saved.csv" "Data tersimpan ke data/umkm_saved.csv" "$TMP/main.out"
check "muat dari umkm_saved.csv" "Muat berhasil: 30 record dari data/umkm_saved.csv" "$TMP/main.out"
check "input non-angka ditolak" "Pilihan tidak valid. Masukkan angka 0..12." "$TMP/main.out"
check "keluar lewat menu 0" "Keluar dari aplikasi." "$TMP/main.out"

# EOF tanpa pilihan 0 harus keluar rapi (tanpa infinite loop).
printf '3\n' | ./app > "$TMP/eof.out" 2>&1
EOF_RC=$?
if [ "$EOF_RC" -eq 0 ]; then
    echo "PASS: EOF keluar dengan exit 0"
else
    echo "FAIL: EOF keluar dengan exit 0 (rc=$EOF_RC)"
    FAILED=1
fi
check "EOF keluar dengan rapi" "EOF terdeteksi. Keluar dari menu." "$TMP/eof.out"

# Bersihkan artefak lalu pastikan tidak tertinggal
rm -f "$ROOT/data/umkm_saved.csv" "$ROOT/data/umkm_saved.csv.tmp" "$ROOT/app"
if [ -n "$SAVED_BACKUP" ] && [ -f "$SAVED_BACKUP" ]; then
    cp "$SAVED_BACKUP" "$ROOT/data/umkm_saved.csv"
    SAVED_BACKUP=""
fi
if [ -f data/umkm_saved.csv ]; then
    echo "FAIL: data/umkm_saved.csv tertinggal"
    FAILED=1
else
    echo "PASS: data/umkm_saved.csv tidak tertinggal"
fi
if [ -f data/umkm_saved.csv.tmp ]; then
    echo "FAIL: data/umkm_saved.csv.tmp tertinggal"
    FAILED=1
else
    echo "PASS: .tmp tidak tertinggal"
fi
if [ -f app ]; then
    echo "FAIL: binary app tertinggal"
    FAILED=1
else
    echo "PASS: binary app tidak tertinggal"
fi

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
