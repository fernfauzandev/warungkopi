#include "../src/ranking.h"
#include "../src/umkm.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct RawRow {
    std::string id;
    std::string nama;
    double jumlah = 0.0;
    double pertumbuhan = 0.0;
    int frekuensi = 0;
    double pendapatan = 0.0;
    double totalBiaya = 0.0;
    std::string status;
};

static std::string trimS(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') { cols.push_back(cur); cur.clear(); }
        else cur.push_back(line[i]);
    }
    cols.push_back(cur);
    return cols;
}

static bool parseDouble(const std::string& s, double& out) {
    std::string t = trimS(s);
    if (t.empty()) return false;
    char* end = nullptr;
    errno = 0;
    out = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE) return false;
    return std::isfinite(out);
}
static bool parseInt(const std::string& s, int& out) {
    std::string t = trimS(s);
    if (t.empty()) return false;
    char* end = nullptr;
    errno = 0;
    long v = std::strtol(t.c_str(), &end, 10);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE) return false;
    if (v < -2147483647L - 1L || v > 2147483647L) return false;
    out = static_cast<int>(v);
    return true;
}

static bool loadRaw(const std::string& path, std::vector<RawRow>& rows, std::string& err) {
    std::ifstream in(path);
    if (!in) { err = "gagal buka " + path; return false; }
    std::string line;
    bool header = false;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trimS(line).empty()) continue;
        std::vector<std::string> c = splitCsv(line);
        if (!header) { header = true; continue; }
        if (c.size() != 14) { err = "jumlah kolom salah baris " + std::to_string(lineNo); return false; }
        RawRow r;
        r.id = trimS(c[0]);
        r.nama = trimS(c[1]);
        if (!parseDouble(c[2], r.jumlah)) { err = "angka buruk baris " + std::to_string(lineNo); return false; }
        if (!parseDouble(c[3], r.pertumbuhan)) { err = "angka buruk baris " + std::to_string(lineNo); return false; }
        if (!parseInt(c[4], r.frekuensi)) { err = "angka buruk baris " + std::to_string(lineNo); return false; }
        if (!parseDouble(c[5], r.pendapatan)) { err = "angka buruk baris " + std::to_string(lineNo); return false; }
        if (!parseDouble(c[6], r.totalBiaya)) { err = "angka buruk baris " + std::to_string(lineNo); return false; }
        r.status = trimS(c[10]);
        rows.push_back(r);
    }
    if (!header) { err = "file kosong"; return false; }
    return true;
}

struct IndRes { double m1; double m2; double s; };

static double normBenefit(double x, double minv, double maxv) {
    if (maxv == minv) return 50.0;
    return 100.0 * (x - minv) / (maxv - minv);
}

int main() {
    const std::string path = "data/dataset_synthetic.csv";
    std::vector<RawRow> rows;
    std::string err;
    if (!loadRaw(path, rows, err)) {
        std::cerr << "ERROR: " << err << "\n";
        return 1;
    }
    std::cout << "Jumlah record dibaca: " << rows.size() << "\n";

    // Kumpulkan min/max dari record VALID saja (independen).
    bool have = false;
    double minJ=0,maxJ=0,minT=0,maxT=0,minF=0,maxF=0,minU=0,maxU=0,minE=0,maxE=0,minM=0,maxM=0;
    int validCount = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].status != "VALID") continue;
        const RawRow& r = rows[i];
        double untung = r.pendapatan - r.totalBiaya;
        double eff = (untung / r.totalBiaya) * 100.0;
        double mar = (untung / r.pendapatan) * 100.0;
        double f = static_cast<double>(r.frekuensi);
        if (!have) {
            minJ=maxJ=r.jumlah; minT=maxT=r.pertumbuhan; minF=maxF=f;
            minU=maxU=untung; minE=maxE=eff; minM=maxM=mar; have = true;
        } else {
            if (r.jumlah < minJ) minJ = r.jumlah;
            if (r.jumlah > maxJ) maxJ = r.jumlah;
            if (r.pertumbuhan < minT) minT = r.pertumbuhan;
            if (r.pertumbuhan > maxT) maxT = r.pertumbuhan;
            if (f < minF) minF = f;
            if (f > maxF) maxF = f;
            if (untung < minU) minU = untung;
            if (untung > maxU) maxU = untung;
            if (eff < minE) minE = eff;
            if (eff > maxE) maxE = eff;
            if (mar < minM) minM = mar;
            if (mar > maxM) maxM = mar;
        }
        ++validCount;
    }
    std::cout << "Record VALID: " << validCount << "\n";

    // Hitung independen
    std::vector<IndRes> indep(rows.size());
    for (size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].status != "VALID") { indep[i].m1 = 0; indep[i].m2 = 0; indep[i].s = 0; continue; }
        const RawRow& r = rows[i];
        double untung = r.pendapatan - r.totalBiaya;
        double eff = (untung / r.totalBiaya) * 100.0;
        double mar = (untung / r.pendapatan) * 100.0;
        double sJ = normBenefit(r.jumlah, minJ, maxJ);
        double sT = normBenefit(r.pertumbuhan, minT, maxT);
        double sF = normBenefit(static_cast<double>(r.frekuensi), minF, maxF);
        double sU = normBenefit(untung, minU, maxU);
        double sE = normBenefit(eff, minE, maxE);
        double sM = normBenefit(mar, minM, maxM);
        indep[i].m1 = 0.50 * sJ + 0.30 * sT + 0.20 * sF;
        indep[i].m2 = 0.50 * sU + 0.30 * sE + 0.20 * sM;
        indep[i].s  = 0.50 * indep[i].m1 + 0.50 * indep[i].m2;
    }

    // Output aplikasi (computeAllScores lewat src/ranking.cpp)
    LoadResult lr = loadCsvTransactional(path);
    if (!lr.ok) {
        std::cerr << "ERROR load app: " << lr.errorMessage << "\n";
        return 1;
    }
    std::string note;
    computeAllScores(lr.head, note);
    std::cout << "Aplikasi: " << note << "\n";

    // Bandingkan per ID (urut sesuai file)
    double maxDiff = 0.0;
    std::string maxDiffId;
    std::string maxDiffField;
    int compared = 0;
    std::cout << std::fixed << std::setprecision(9);
    std::cout << "\nPerbandingan (VALID saja):\n";
    std::cout << "ID        diffM1        diffM2        diffS\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].status != "VALID") continue;
        Node* n = findNodeById(lr.head, rows[i].id);
        if (n == nullptr) {
            std::cerr << "ERROR: ID tidak ditemukan di app: " << rows[i].id << "\n";
            clearList(lr.head, lr.tail);
            return 1;
        }
        double d1 = std::fabs(indep[i].m1 - n->data.skorM1);
        double d2 = std::fabs(indep[i].m2 - n->data.skorM2);
        double d3 = std::fabs(indep[i].s  - n->data.skorAkhir);
        std::cout << rows[i].id << "  " << d1 << "  " << d2 << "  " << d3 << "\n";
        if (d1 > maxDiff) { maxDiff = d1; maxDiffId = rows[i].id; maxDiffField = "M1"; }
        if (d2 > maxDiff) { maxDiff = d2; maxDiffId = rows[i].id; maxDiffField = "M2"; }
        if (d3 > maxDiff) { maxDiff = d3; maxDiffId = rows[i].id; maxDiffField = "S"; }
        ++compared;
    }
    std::cout << "\nDibandingkan: " << compared << " record\n";
    std::cout << "Selisih terbesar: " << maxDiff << " (ID=" << (maxDiffId.empty()?"-":maxDiffId) << ", field=" << (maxDiffField.empty()?"-":maxDiffField) << ")\n";
    bool pass = (maxDiff < 1e-9);
    std::cout << "HASIL: " << (pass ? "PASS" : "FAIL") << " (kriteria: selisih < 1e-9)\n";

    clearList(lr.head, lr.tail);
    return pass ? 0 : 1;
}
