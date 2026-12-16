# Catatan Tahap 04 — Pointer & Singly Linked List (K13)

## Struktur data
- `struct Candidate`: menyimpan field data UMKM (identitas, indikator M1, field sumber M2 `pendapatan`/`totalBiaya`, turunan M2, status, catatan, skor).
- `struct Node { Candidate data; Node* next; }`: node singly linked list manual.
- `head` menunjuk node pertama; `tail` (opsional) menunjuk node terakhir untuk append O(1). List kosong: `head == nullptr` dan `tail == nullptr`.

## Pointer & alamat (konseptual)
- `Node*` menyimpan alamat node dinamis. `new Node()` mengalokasikan node di heap dan mengembalikan alamatnya; `delete` membebaskannya.
- Ilustrasi konseptual (alamat hanya contoh):
```text
head -> [0x100 | data: UMKM001 | next: 0x160] -> [0x160 | data: UMKM002 | next: 0x1A0] -> [0x1A0 | data: UMKM003 | next: nullptr] <- tail
```
- Traversal: mulai dari alamat di `head`, lalu ikuti `next` sampai `nullptr`.
- Insert (append): set `tail->next = nodeBaru` lalu `tail = nodeBaru` (O(1)); tetapi `insertNode` tetap O(n) karena cek duplikat ID dengan traversal.
- Delete: simpan `prev` dan `cur`; sambung `prev->next = cur->next` (atau pindah `head`), lalu `delete cur`. Setelah `clearList` set `head = tail = nullptr` untuk mencegah dangling pointer/double free.
- Selalu cek `nullptr` sebelum dereference.

## CRUD & kompleksitas
| Operasi | Kompleksitas waktu | Catatan |
|---|---:|---|
| `insertNode` | O(n) | validasi + cek duplikat ID (traversal) + append |
| `appendNode` | O(1) | dengan pointer `tail` |
| Traverse/display | O(n) | kunjungi tiap node |
| Find by ID | O(n) | linear traversal |
| Update by ID | O(n) | find + validasi + assign |
| Delete by ID | O(n) | find + unlink + delete |
| Count | O(n) | traversal |
| Clear/destructor | O(n) | delete semua node |

## Aturan validasi/muat CSV
- ID hanya boleh huruf, angka, `-`, `_` (tanpa spasi). Validasi ID dilakukan pada nilai **mentah** (tanpa `trim`), sehingga ID dengan spasi di depan/belakang (mis. `"U1 "` / `" U2"`) ditolak. Pengecekan "ID kosong" tetap memakai `trim`.
  - `insertNode` menolak ID terlarang/spasi (return false + pesan, tidak disimpan).
  - `validateAndDerive` memberi status `INVALID` untuk ID terlarang/spasi.
  - Muat CSV memperlakukan ID kosong/terlarang sebagai format rusak (muat gagal + nomor baris).
- Muat CSV **transaksional** (temp list). Format rusak => muat gagal + nomor baris, tanpa record parsial, data aktif tidak berubah.
- Format rusak mencakup: jumlah kolom salah, kolom angka/ID tidak valid, nilai non-finite (`nan`,`inf`), overflow numerik (`ERANGE`/di luar range int), ID kosong/terlarang (termasuk spasi), ID duplikat dalam file.
- Field numerik kosong / field wajib kosong => `DATA_INCOMPLETE` (record tetap dimuat).
- `totalBiaya==0` / `pendapatan==0` / nilai negatif tidak sah / hasil turunan non-finite => `INVALID`.
- `namaUsaha` mengandung koma/kutip/newline => ditolak oleh `insertNode`/`updateNodeById` (return false + pesan; record tidak disimpan). Validator juga menandai INVALID sebagai guard.
- `saveCsv` menulis ke path yang diminta (aplikasi dirancang menyimpan ke `data/umkm_saved.csv`, bukan menimpa dataset sumber).

## Uji (tahap 04)
Fixture terpisah di `data/test_fixtures/` (tidak dicampur 30 record utama):
- `invalid_values.csv`: kosong -> DATA_INCOMPLETE, totalBiaya 0 -> INVALID, pendapatan 0 -> INVALID, nilai negatif -> INVALID.
- `malformed_bad_number.csv`: teks di kolom angka -> gagal muat + nomor baris.
- `malformed_columns.csv`: jumlah kolom salah -> gagal muat + nomor baris.
- `malformed_nan.csv`, `malformed_inf.csv`, `malformed_overflow.csv`: non-finite/overflow -> gagal muat + nomor baris.
- `malformed_bad_id.csv`: ID karakter terlarang -> gagal muat + nomor baris.
- `duplicate_id.csv`: ID duplikat -> gagal muat.

Kasus uji: list kosong, insert/find/update/duplicate, delete awal/tengah/akhir, load 30 record valid, malformed tanpa record parsial, missing file, nan/inf/overflow, ID terlarang (`U,1`, `U"1`, `U 1`) ditolak, nama berkoma/kutip ditolak (insert/update), save+load roundtrip termasuk record INVALID/DATA_INCOMPLETE bernama aman. Build test dengan `-fsanitize=address,undefined`.
