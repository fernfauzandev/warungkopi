#include "umkm.h"

#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

enum class ParseNum { OK, EMPTY, BAD };

static ParseNum parseDoubleField(const std::string& s, double& out) {
    std::string t = trim(s);
    if (t.empty()) return ParseNum::EMPTY;
    errno = 0;
    char* end = nullptr;
    out = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0') return ParseNum::BAD;
    if (errno == ERANGE) return ParseNum::BAD;
    if (!std::isfinite(out)) return ParseNum::BAD;
    return ParseNum::OK;
}

static ParseNum parseIntField(const std::string& s, int& out) {
    std::string t = trim(s);
    if (t.empty()) return ParseNum::EMPTY;
    errno = 0;
    char* end = nullptr;
    long v = std::strtol(t.c_str(), &end, 10);
    if (end == t.c_str() || *end != '\0') return ParseNum::BAD;
    if (errno == ERANGE) return ParseNum::BAD;
    if (v < std::numeric_limits<int>::min() || v > std::numeric_limits<int>::max()) return ParseNum::BAD;
    out = static_cast<int>(v);
    return ParseNum::OK;
}

static bool hasUnsafeNameChars(const std::string& name) {
    for (char ch : name) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') return true;
    }
    return false;
}

static bool isValidIdChars(const std::string& id) {
    if (id.empty()) return false;
    for (char ch : id) {
        const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                        (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        if (!ok) return false;
    }
    return true;
}

Candidate validateAndDerive(Candidate c) {
    c.status = "VALID";
    c.catatanStatus.clear();

    // required string fields
    if (trim(c.id).empty() || trim(c.namaUsaha).empty()) {
        c.status = "DATA_INCOMPLETE";
        c.catatanStatus = "field wajib kosong";
        return c;
    }
    // ID divalidasi pada nilai mentah (tanpa trim): spasi depan/belakang ditolak.
    if (!isValidIdChars(c.id)) {
        c.status = "INVALID";
        c.catatanStatus = "id mengandung karakter terlarang";
        return c;
    }
    if (hasUnsafeNameChars(c.namaUsaha)) {
        c.status = "INVALID";
        c.catatanStatus = "namaUsaha mengandung koma/kutip/newline";
        return c;
    }
    if (!std::isfinite(c.jumlahPenjualan) || !std::isfinite(c.pertumbuhanPenjualan) ||
        !std::isfinite(c.pendapatan) || !std::isfinite(c.totalBiaya)) {
        c.status = "INVALID";
        c.catatanStatus = "nilai numerik non-finite";
        return c;
    }
    // numeric completeness is represented by caller; here check domain rules
    if (c.jumlahPenjualan < 0 || c.frekuensiTransaksi < 0) {
        c.status = "INVALID";
        c.catatanStatus = "nilai penjualan/frekuensi negatif";
        return c;
    }
    if (c.pendapatan < 0 || c.totalBiaya < 0) {
        c.status = "INVALID";
        c.catatanStatus = "pendapatan/totalBiaya negatif";
        return c;
    }
    if (c.totalBiaya == 0.0) {
        c.status = "INVALID";
        c.catatanStatus = "totalBiaya nol";
        return c;
    }
    if (c.pendapatan == 0.0) {
        c.status = "INVALID";
        c.catatanStatus = "pendapatan nol";
        return c;
    }
    c.keuntunganBersih = c.pendapatan - c.totalBiaya;
    c.efisiensiBiaya = (c.keuntunganBersih / c.totalBiaya) * 100.0;
    c.marginKeuntungan = (c.keuntunganBersih / c.pendapatan) * 100.0;
    if (!std::isfinite(c.keuntunganBersih) || !std::isfinite(c.efisiensiBiaya) || !std::isfinite(c.marginKeuntungan)) {
        c.status = "INVALID";
        c.catatanStatus = "hasil turunan non-finite";
        return c;
    }
    return c;
}

bool isValidRecord(const Candidate& c) { return c.status == "VALID"; }

Node* createNode(const Candidate& c) {
    Node* n = new Node();
    n->data = c;
    n->next = nullptr;
    return n;
}

void appendNode(Node*& head, Node*& tail, Node* node) {
    if (node == nullptr) return;
    node->next = nullptr;
    if (head == nullptr) {
        head = tail = node;
        return;
    }
    tail->next = node;
    tail = node;
}

bool insertNode(Node*& head, Node*& tail, const Candidate& c, std::string& error) {
    Candidate v = validateAndDerive(c);
    if (trim(v.id).empty()) {
        error = "ID kosong";
        return false;
    }
    // ID divalidasi pada nilai mentah (tanpa trim): spasi depan/belakang ditolak.
    if (!isValidIdChars(v.id)) {
        error = "ID mengandung karakter terlarang (hanya huruf/angka/-/_)";
        return false;
    }
    if (hasUnsafeNameChars(v.namaUsaha)) {
        error = "namaUsaha mengandung koma/kutip/newline";
        return false;
    }
    if (findNodeById(head, v.id) != nullptr) {
        error = "ID duplikat: " + v.id;
        return false;
    }
    Node* n = createNode(v);
    appendNode(head, tail, n);
    return true;
}

Node* findNodeById(Node* head, const std::string& id) {
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

bool updateNodeById(Node* head, const std::string& id, const Candidate& newData, std::string& error) {
    Node* node = findNodeById(head, id);
    if (node == nullptr) {
        error = "ID tidak ditemukan: " + id;
        return false;
    }
    Candidate c = newData;
    c.id = id; // ID tidak diubah lewat update ini
    Candidate v = validateAndDerive(c);
    if (hasUnsafeNameChars(v.namaUsaha)) {
        error = "namaUsaha mengandung koma/kutip/newline";
        return false;
    }
    node->data = v;
    return true;
}

bool deleteNodeById(Node*& head, Node*& tail, const std::string& id, std::string& error) {
    Node* cur = head;
    Node* prev = nullptr;
    while (cur != nullptr && cur->data.id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        error = "ID tidak ditemukan: " + id;
        return false;
    }
    if (prev == nullptr) {
        head = cur->next;
    } else {
        prev->next = cur->next;
    }
    if (cur == tail) tail = prev;
    delete cur;
    return true;
}

int countNodes(Node* head) {
    int n = 0;
    Node* cur = head;
    while (cur != nullptr) {
        ++n;
        cur = cur->next;
    }
    return n;
}

int indexOfNodeId(Node* head, const std::string& id) {
    int idx = 0;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) return idx;
        ++idx;
        cur = cur->next;
    }
    return -1;
}

void displayList(Node* head) {
    std::cout << std::left << std::setw(9) << "ID" << std::setw(16) << "Nama"
              << std::right << std::setw(10) << "Jual" << std::setw(10) << "Tumbuh%"
              << std::setw(8) << "Freq" << std::setw(14) << "Pendapatan"
              << std::setw(14) << "Biaya" << std::setw(14) << "Untung"
              << std::setw(10) << "Eff%" << std::setw(10) << "Margin%"
              << "  " << std::left << std::setw(14) << "Status" << "Catatan" << "\n";
    Node* cur = head;
    std::cout << std::fixed << std::setprecision(2);
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        std::cout << std::left << std::setw(9) << c.id << std::setw(16) << c.namaUsaha
                  << std::right << std::setw(10) << c.jumlahPenjualan
                  << std::setw(10) << c.pertumbuhanPenjualan
                  << std::setw(8) << c.frekuensiTransaksi
                  << std::setw(14) << c.pendapatan
                  << std::setw(14) << c.totalBiaya
                  << std::setw(14) << c.keuntunganBersih
                  << std::setw(10) << c.efisiensiBiaya
                  << std::setw(10) << c.marginKeuntungan
                  << "  " << std::left << std::setw(14) << c.status << c.catatanStatus << "\n";
        cur = cur->next;
    }
}

void clearList(Node*& head, Node*& tail) {
    Node* cur = head;
    while (cur != nullptr) {
        Node* next = cur->next;
        delete cur;
        cur = next;
    }
    head = nullptr;
    tail = nullptr;
}

static std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    for (char ch : line) {
        if (ch == ',') {
            cols.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    cols.push_back(cur);
    return cols;
}

static std::string formatNumber(double v) {
    std::ostringstream oss;
    // Presisi cukup untuk round-trip (hindari pembulatan fixed 2 desimal saat simpan).
    // std::defaultfloat menghilangkan ekor nol tak perlu.
    oss << std::setprecision(15) << std::defaultfloat << v;
    return oss.str();
}

std::string candidateToCsvRow(const Candidate& c) {
    std::string origin = c.dataOrigin.empty() ? "MANUAL" : c.dataOrigin;
    std::ostringstream oss;
    oss << c.id << ',' << c.namaUsaha << ','
        << formatNumber(c.jumlahPenjualan) << ','
        << formatNumber(c.pertumbuhanPenjualan) << ','
        << c.frekuensiTransaksi << ','
        << formatNumber(c.pendapatan) << ','
        << formatNumber(c.totalBiaya) << ','
        << formatNumber(c.keuntunganBersih) << ','
        << formatNumber(c.efisiensiBiaya) << ','
        << formatNumber(c.marginKeuntungan) << ','
        << c.status << ',' << c.catatanStatus << ','
        << origin << ',' << c.seed;
    return oss.str();
}

LoadResult loadCsvTransactional(const std::string& path) {
    LoadResult res;
    std::ifstream in(path);
    if (!in) {
        res.errorMessage = "Gagal membuka file: " + path;
        return res;
    }
    std::string line;
    int lineNo = 0;
    bool headerSeen = false;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string t = trim(line);
        if (t.empty()) continue;
        std::vector<std::string> cols = splitCsvLine(line);
        if (!headerSeen) {
            headerSeen = true;
            // header check minimal
            if (cols.size() < 12) {
                res.errorMessage = "Header CSV tidak valid (kolom kurang) pada baris " + std::to_string(lineNo);
                clearList(res.head, res.tail);
                res.count = 0;
                res.errorLine = lineNo;
                return res;
            }
            continue;
        }
        // expect 14 columns as produced by generator; allow only exact
        if (cols.size() != 14) {
            res.errorMessage = "Format rusak (jumlah kolom salah) pada baris " + std::to_string(lineNo);
            res.errorLine = lineNo;
            clearList(res.head, res.tail);
            res.count = 0;
            return res;
        }
        Candidate c;
        c.id = trim(cols[0]);
        c.namaUsaha = trim(cols[1]);
        bool formatBad = false;
        bool hasEmptyNumeric = false;
        double d = 0.0; int iv = 0;
        ParseNum p;
        p = parseDoubleField(cols[2], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.jumlahPenjualan = d;
        p = parseDoubleField(cols[3], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.pertumbuhanPenjualan = d;
        p = parseIntField(cols[4], iv);    if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; iv = 0; } c.frekuensiTransaksi = iv;
        p = parseDoubleField(cols[5], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.pendapatan = d;
        p = parseDoubleField(cols[6], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.totalBiaya = d;
        p = parseDoubleField(cols[7], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.keuntunganBersih = d; // will be recomputed
        p = parseDoubleField(cols[8], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.efisiensiBiaya = d;
        p = parseDoubleField(cols[9], d); if (p == ParseNum::BAD) formatBad = true; else if (p == ParseNum::EMPTY) { hasEmptyNumeric = true; d = 0.0; } c.marginKeuntungan = d;
        c.status = trim(cols[10]);
        c.catatanStatus = trim(cols[11]);
        c.dataOrigin = trim(cols[12]);
        if (c.dataOrigin.empty()) c.dataOrigin = "MANUAL";
        {
            int seedVal = 0;
            ParseNum pSeed = parseIntField(cols[13], seedVal);
            if (pSeed == ParseNum::BAD) {
                res.errorMessage = "Format rusak (seed tidak valid) pada baris " + std::to_string(lineNo);
                res.errorLine = lineNo;
                clearList(res.head, res.tail);
                res.count = 0;
                return res;
            }
            c.seed = (pSeed == ParseNum::EMPTY) ? 0 : seedVal;
        }
        if (formatBad || c.id.empty() || !isValidIdChars(c.id)) {
            res.errorMessage = "Format rusak (kolom angka/ID tidak valid) pada baris " + std::to_string(lineNo);
            res.errorLine = lineNo;
            clearList(res.head, res.tail);
            res.count = 0;
            return res;
        }

        Candidate derived = c;
        if (hasEmptyNumeric || c.status == "DATA_INCOMPLETE" || trim(c.namaUsaha).empty()) {
            derived.status = "DATA_INCOMPLETE";
            if (derived.catatanStatus.empty()) derived.catatanStatus = "field kosong/tidak diketahui";
        } else {
            derived = validateAndDerive(c);
        }
        // duplikat ID dalam file juga dianggap data rusak agar tidak masuk parsial
        if (findNodeById(res.head, derived.id) != nullptr) {
            res.errorMessage = "Format/data rusak (ID duplikat) pada baris " + std::to_string(lineNo) + ": " + derived.id;
            res.errorLine = lineNo;
            clearList(res.head, res.tail);
            res.count = 0;
            return res;
        }
        Node* node = createNode(derived);
        appendNode(res.head, res.tail, node);
        res.count++;
    }
    if (!headerSeen) {
        res.errorMessage = "File CSV kosong: " + path;
        clearList(res.head, res.tail);
        return res;
    }
    res.ok = true;
    return res;
}

bool saveCsv(Node* head, const std::string& path, std::string& error) {
    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream out(tmpPath);
        if (!out) {
            error = "Gagal membuka file sementara untuk tulis: " + tmpPath;
            return false;
        }
        out << "id,namaUsaha,jumlahPenjualan,pertumbuhanPenjualan,frekuensiTransaksi,"
               "pendapatan,totalBiaya,keuntunganBersih,efisiensiBiaya,marginKeuntungan,"
               "status,catatanStatus,data_origin,seed\n";
        if (!out.good()) {
            error = "Gagal menulis header ke file sementara: " + tmpPath;
            out.close();
            std::remove(tmpPath.c_str());
            return false;
        }
        Node* cur = head;
        while (cur != nullptr) {
            out << candidateToCsvRow(cur->data) << "\n";
            if (!out.good()) {
                error = "Gagal menulis data ke file sementara: " + tmpPath;
                out.close();
                std::remove(tmpPath.c_str());
                return false;
            }
            cur = cur->next;
        }
        out.flush();
        if (!out.good()) {
            error = "Gagal flush file sementara: " + tmpPath;
            out.close();
            std::remove(tmpPath.c_str());
            return false;
        }
        out.close();
        if (out.fail()) {
            error = "Gagal menutup file sementara: " + tmpPath;
            std::remove(tmpPath.c_str());
            return false;
        }
    }
    if (std::rename(tmpPath.c_str(), path.c_str()) != 0) {
        error = "Gagal mengganti file tujuan (rename): " + path;
        std::remove(tmpPath.c_str());
        return false;
    }
    error.clear();
    return true;
}
