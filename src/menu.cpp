#include "menu.h"
#include "history_stack.h"
#include "ranking.h"
#include "sort_search.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>

static std::string trimLocal(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

ReadStatus readRawLine(std::istream& in, std::string& out) {
    std::string line;
    if (!std::getline(in, line)) return ReadStatus::EOF_REACHED;
    if (trimLocal(line).empty()) return ReadStatus::INVALID;
    out = line; // raw: spasi depan/belakang sengaja dipertahankan untuk validasi ID
    return ReadStatus::OK;
}

ReadStatus readNonEmptyLine(std::istream& in, std::string& out) {
    std::string raw;
    ReadStatus s = readRawLine(in, raw);
    if (s != ReadStatus::OK) return s;
    out = trimLocal(raw);
    return ReadStatus::OK;
}

ReadStatus readMenuChoice(std::istream& in, int lo, int hi, int& out) {
    std::string raw;
    ReadStatus s = readRawLine(in, raw);
    if (s != ReadStatus::OK) return s;
    const std::string t = trimLocal(raw);
    char* end = nullptr;
    errno = 0;
    const long v = std::strtol(t.c_str(), &end, 10);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE) return ReadStatus::INVALID;
    if (v < lo || v > hi) return ReadStatus::INVALID;
    out = static_cast<int>(v);
    return ReadStatus::OK;
}

ReadStatus readDoubleValue(std::istream& in, double& out) {
    std::string raw;
    ReadStatus s = readRawLine(in, raw);
    if (s != ReadStatus::OK) return s;
    const std::string t = trimLocal(raw);
    char* end = nullptr;
    errno = 0;
    const double v = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE || !std::isfinite(v)) {
        return ReadStatus::INVALID;
    }
    out = v;
    return ReadStatus::OK;
}

ReadStatus readIntValue(std::istream& in, int& out) {
    std::string raw;
    ReadStatus s = readRawLine(in, raw);
    if (s != ReadStatus::OK) return s;
    const std::string t = trimLocal(raw);
    char* end = nullptr;
    errno = 0;
    const long v = std::strtol(t.c_str(), &end, 10);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE ||
        v < std::numeric_limits<int>::min() || v > std::numeric_limits<int>::max()) {
        return ReadStatus::INVALID;
    }
    out = static_cast<int>(v);
    return ReadStatus::OK;
}

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

bool loadDataFromPath(Node*& head, Node*& tail, HistoryStack& history,
                      const std::string& path, std::string& message) {
    LoadResult r = loadCsvTransactional(path);
    if (!r.ok) {
        message = "Muat gagal: " + r.errorMessage; // data aktif & stack tidak disentuh
        return false;
    }
    clearList(head, tail); // replace-after-success
    head = r.head;
    tail = r.tail;
    initStack(history); // stack dikosongkan setiap muat sukses
    message = "Muat berhasil: " + std::to_string(r.count) + " record dari " + path;
    return true;
}

bool loadDataAuto(Node*& head, Node*& tail, HistoryStack& history, std::string& message) {
    if (fileExists("data/umkm_saved.csv")) {
        return loadDataFromPath(head, tail, history, "data/umkm_saved.csv", message);
    }
    return loadDataFromPath(head, tail, history, "data/dataset_synthetic.csv", message);
}

void showMenu(std::ostream& out) {
    out << "\n=== K13 - Pengelolaan Kinerja UMKM ===\n"
        << "1. Muat data (prioritas umkm_saved.csv, fallback dataset_synthetic.csv)\n"
        << "2. Muat ulang dataset sumber (data/dataset_synthetic.csv)\n"
        << "3. Tampilkan semua data\n"
        << "4. Tambah data UMKM\n"
        << "5. Ubah data UMKM\n"
        << "6. Hapus data UMKM\n"
        << "7. Cari data UMKM (ID/Nama)\n"
        << "8. Hitung skor (M1, M2, S)\n"
        << "9. Tampilkan ranking (VALID saja)\n"
        << "10. Tampilkan riwayat aksi (stack)\n"
        << "11. Undo aksi terakhir (stack pop)\n"
        << "12. Simpan data ke data/umkm_saved.csv\n"
        << "0. Keluar\n"
        << "Pilihan: ";
}

static void printCandidate(std::ostream& out, const Candidate& c) {
    out << std::left << std::setw(10) << c.id
        << std::setw(18) << c.namaUsaha
        << std::setw(18) << c.status
        << (c.catatanStatus.empty() ? "-" : c.catatanStatus) << "\n";
}

// Mengumpulkan field dari input; mengembalikan false jika EOF/invalid (aksi dibatalkan).
static bool readCandidateFields(std::istream& in, std::ostream& out, bool askId, Candidate& result) {
    Candidate c;
    if (askId) {
        out << "ID: ";
        std::string id;
        ReadStatus s = readRawLine(in, id);
        if (s == ReadStatus::EOF_REACHED) return false;
        if (s != ReadStatus::OK || id.empty() || id != trimLocal(id)) {
            out << "ID tidak valid (kosong atau mengandung spasi). Aksi dibatalkan.\n";
            return false;
        }
        c.id = id;
        c.dataOrigin = "MANUAL";
        c.seed = 0;
    } else {
        c.id = result.id;
        c.dataOrigin = result.dataOrigin.empty() ? "MANUAL" : result.dataOrigin;
        c.seed = result.seed;
    }

    out << "Nama usaha: ";
    std::string nama;
    ReadStatus s = readNonEmptyLine(in, nama);
    if (s == ReadStatus::EOF_REACHED) return false;
    if (s != ReadStatus::OK) {
        out << "Nama kosong. Aksi dibatalkan.\n";
        return false;
    }
    c.namaUsaha = nama;

    out << "Jumlah penjualan: ";
    double jual = 0.0;
    s = readDoubleValue(in, jual);
    if (s != ReadStatus::OK) {
        out << (s == ReadStatus::EOF_REACHED ? "EOF. Aksi dibatalkan.\n"
                                             : "Jumlah penjualan tidak valid. Aksi dibatalkan.\n");
        return false;
    }
    c.jumlahPenjualan = jual;

    out << "Pertumbuhan penjualan (%): ";
    double tumbuh = 0.0;
    s = readDoubleValue(in, tumbuh);
    if (s != ReadStatus::OK) {
        out << (s == ReadStatus::EOF_REACHED ? "EOF. Aksi dibatalkan.\n"
                                             : "Pertumbuhan tidak valid. Aksi dibatalkan.\n");
        return false;
    }
    c.pertumbuhanPenjualan = tumbuh;

    out << "Frekuensi transaksi: ";
    int freq = 0;
    s = readIntValue(in, freq);
    if (s != ReadStatus::OK) {
        out << (s == ReadStatus::EOF_REACHED ? "EOF. Aksi dibatalkan.\n"
                                             : "Frekuensi tidak valid. Aksi dibatalkan.\n");
        return false;
    }
    c.frekuensiTransaksi = freq;

    out << "Pendapatan: ";
    double pend = 0.0;
    s = readDoubleValue(in, pend);
    if (s != ReadStatus::OK) {
        out << (s == ReadStatus::EOF_REACHED ? "EOF. Aksi dibatalkan.\n"
                                             : "Pendapatan tidak valid. Aksi dibatalkan.\n");
        return false;
    }
    c.pendapatan = pend;

    out << "Total biaya: ";
    double biaya = 0.0;
    s = readDoubleValue(in, biaya);
    if (s != ReadStatus::OK) {
        out << (s == ReadStatus::EOF_REACHED ? "EOF. Aksi dibatalkan.\n"
                                             : "Total biaya tidak valid. Aksi dibatalkan.\n");
        return false;
    }
    c.totalBiaya = biaya;

    result = validateAndDerive(c);
    if (result.status != "VALID") {
        out << "Peringatan: record disimpan dengan status " << result.status
            << " (" << result.catatanStatus << ") dan tidak masuk ranking.\n";
    }
    return true;
}

static void showScoreTable(std::ostream& out, Node* head) {
    std::string note;
    computeAllScores(head, note);
    out << note << "\n";
    if (head == nullptr) {
        out << "Data kosong.\n";
        return;
    }
    int validCount = 0;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") ++validCount;
        cur = cur->next;
    }
    if (validCount == 0) {
        out << "Tidak ada record VALID untuk dihitung.\n";
        return;
    }
    out << std::left << std::setw(10) << "ID" << std::setw(16) << "Nama"
        << std::right << std::setw(10) << "M1" << std::setw(10) << "M2"
        << std::setw(10) << "S" << "\n" << std::fixed << std::setprecision(2);
    cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            out << std::left << std::setw(10) << c.id
                << std::setw(16) << c.namaUsaha
                << std::right << std::setw(10) << c.skorM1
                << std::setw(10) << c.skorM2
                << std::setw(10) << c.skorAkhir << "\n";
        }
        cur = cur->next;
    }
    out << std::defaultfloat;
}

static void pushHistoryOrWarn(HistoryStack& history, const HistoryAction& action, std::ostream& out) {
    std::string err;
    if (!push(history, action, err)) {
        out << "Peringatan: " << err << "\n";
    }
}

void runMenu(Node*& head, Node*& tail, HistoryStack& history, std::istream& in, std::ostream& out) {
    bool loop = true;
    while (loop) {
        showMenu(out);
        int choice = 0;
        ReadStatus s = readMenuChoice(in, 0, 12, choice);
        if (s == ReadStatus::EOF_REACHED) {
            out << "EOF terdeteksi. Keluar dari menu.\n";
            break;
        }
        if (s == ReadStatus::INVALID) {
            out << "Pilihan tidak valid. Masukkan angka 0..12.\n";
            continue;
        }

        switch (choice) {
        case 1: {
            std::string msg;
            loadDataAuto(head, tail, history, msg);
            out << msg << "\n";
            break;
        }
        case 2: {
            std::string msg;
            loadDataFromPath(head, tail, history, "data/dataset_synthetic.csv", msg);
            out << msg << "\n";
            break;
        }
        case 3:
            if (head == nullptr) out << "Data kosong.\n";
            else displayList(head);
            break;
        case 4: {
            Candidate c;
            if (!readCandidateFields(in, out, true, c)) break;
            std::string error;
            if (insertNode(head, tail, c, error)) {
                Node* inserted = findNodeById(head, c.id);
                HistoryAction a;
                a.jenis = ActionType::ADD;
                a.sesudah = (inserted != nullptr) ? inserted->data : c;
                a.posisi = indexOfNodeId(head, c.id);
                pushHistoryOrWarn(history, a, out);
                out << "Data berhasil ditambah.\n";
            } else {
                out << "Gagal menambah: " << error << "\n";
            }
            break;
        }
        case 5: {
            out << "ID yang akan diubah: ";
            std::string id;
            s = readRawLine(in, id);
            if (s == ReadStatus::EOF_REACHED) break;
            if (s != ReadStatus::OK) {
                out << "ID kosong. Aksi dibatalkan.\n";
                break;
            }
            Node* node = linearSearchById(head, id); // Linear Search manual
            if (node == nullptr) {
                out << "Data tidak ditemukan: " << id << "\n";
                break;
            }
            Candidate before = node->data;
            Candidate updated = node->data;
            if (!readCandidateFields(in, out, false, updated)) break;
            std::string error;
            if (updateNodeById(head, id, updated, error)) {
                Node* afterNode = findNodeById(head, id);
                HistoryAction a;
                a.jenis = ActionType::EDIT;
                a.sebelum = before;
                a.sesudah = (afterNode != nullptr) ? afterNode->data : updated;
                a.posisi = indexOfNodeId(head, id);
                pushHistoryOrWarn(history, a, out);
                out << "Data berhasil diubah.\n";
            } else {
                out << "Gagal mengubah: " << error << "\n";
            }
            break;
        }
        case 6: {
            out << "ID yang akan dihapus: ";
            std::string id;
            s = readRawLine(in, id);
            if (s == ReadStatus::EOF_REACHED) break;
            if (s != ReadStatus::OK) {
                out << "ID kosong. Aksi dibatalkan.\n";
                break;
            }
            Node* target = linearSearchById(head, id); // Linear Search manual
            if (target == nullptr) {
                out << "Data tidak ditemukan: " << id << "\n";
                break;
            }
            HistoryAction a;
            a.jenis = ActionType::DELETE;
            a.sebelum = target->data;
            a.posisi = indexOfNodeId(head, id);
            std::string error;
            if (deleteNodeById(head, tail, id, error)) {
                pushHistoryOrWarn(history, a, out);
                out << "Data berhasil dihapus.\n";
            } else {
                out << "Gagal menghapus: " << error << "\n";
            }
            break;
        }
        case 7: {
            out << "Cari berdasarkan (id/nama): ";
            std::string key;
            s = readNonEmptyLine(in, key);
            if (s == ReadStatus::EOF_REACHED) break;
            if (s != ReadStatus::OK) {
                out << "Kunci kosong. Pencarian dibatalkan.\n";
                break;
            }
            Node* found = nullptr;
            if (key == "id" || key == "ID") {
                out << "ID: ";
                std::string id;
                s = readRawLine(in, id);
                if (s != ReadStatus::OK) break;
                found = linearSearchById(head, id); // Linear Search manual
            } else if (key == "nama" || key == "Nama") {
                out << "Nama: ";
                std::string nama;
                s = readNonEmptyLine(in, nama);
                if (s != ReadStatus::OK) break;
                found = linearSearchByNama(head, nama); // Linear Search manual
            } else {
                out << "Kunci harus 'id' atau 'nama'.\n";
                break;
            }
            if (found == nullptr) out << "Data tidak ditemukan.\n";
            else {
                out << "Data ditemukan:\n";
                printCandidate(out, found->data);
            }
            break;
        }
        case 8:
            showScoreTable(out, head);
            break;
        case 9:
            showRanking(head); // Call Stack: runMenu -> showRanking -> buildRanking -> computeAllScores
            break;
        case 10:
            displayHistory(history, out);
            break;
        case 11: {
            HistoryAction action;
            std::string error;
            if (!pop(history, action, error)) {
                out << error << "\n";
                break;
            }
            std::string undoError;
            if (undoAction(head, tail, action, undoError)) {
                out << "Undo berhasil: " << actionTypeName(action.jenis) << " dibatalkan.\n";
            } else {
                // Kembalikan aksi ke stack agar riwayat tidak hilang saat undo gagal.
                std::string pushErr;
                if (!push(history, action, pushErr)) {
                    out << "Undo gagal: " << undoError << " (dan riwayat tidak bisa dikembalikan: " << pushErr << ")\n";
                } else {
                    out << "Undo gagal: " << undoError << "\n";
                }
            }
            break;
        }
        case 12: {
            std::string error;
            if (saveCsv(head, "data/umkm_saved.csv", error)) {
                out << "Data tersimpan ke data/umkm_saved.csv\n";
            } else {
                out << "Gagal menyimpan: " << error << "\n";
            }
            break;
        }
        case 0:
            out << "Keluar dari aplikasi.\n";
            loop = false;
            break;
        default:
            out << "Pilihan tidak valid.\n";
            break;
        }
    }
}
