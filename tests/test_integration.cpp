#include "../src/umkm.h"
#include "../src/ranking.h"
#include "../src/sort_search.h"
#include "../src/menu.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static int g_fail = 0;

#define CHECK(expr) do { \
    bool _ok = static_cast<bool>(expr); \
    if (!_ok) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " " << #expr << "\n"; \
        ++g_fail; \
    } \
} while(0)

static bool close(double a, double b) { return std::fabs(a - b) <= 1e-9; }

static void testDatasetRanking() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok);
    CHECK(r.count == 30);
    CHECK(countNodes(r.head) == 30);
    if (!r.ok) return;

    std::string note;
    std::vector<Candidate> ranked = buildRanking(r.head, note);
    CHECK(ranked.size() == 30);
    CHECK(note.find("Skor dihitung untuk 30 record VALID") != std::string::npos);

    CHECK(ranked[0].id == "UMKM002");
    CHECK(std::fabs(ranked[0].skorAkhir - 93.767042861) < 1e-6); // ~93.77
    CHECK(ranked.back().id == "UMKM001");
    CHECK(std::fabs(ranked.back().skorAkhir - 4.174410133) < 1e-6); // ~4.17

    // UMKM003 dan UMKM004 punya skor identik; tie-break ID asc menaruh 003 tepat di depan 004.
    int i3 = -1, i4 = -1;
    for (size_t i = 0; i < ranked.size(); ++i) {
        if (ranked[i].id == "UMKM003") i3 = static_cast<int>(i);
        if (ranked[i].id == "UMKM004") i4 = static_cast<int>(i);
    }
    CHECK(i3 >= 0 && i4 >= 0);
    CHECK(i3 + 1 == i4);
    CHECK(close(ranked[i3].skorAkhir, ranked[i4].skorAkhir));

    // S = 0.50*M1 + 0.50*M2 untuk setiap baris; urutan tidak menaik.
    for (size_t i = 0; i < ranked.size(); ++i) {
        const Candidate& c = ranked[i];
        CHECK(c.status == "VALID");
        CHECK(close(c.skorAkhir, 0.50 * c.skorM1 + 0.50 * c.skorM2));
        CHECK(c.skorAkhir >= -1e-9 && c.skorAkhir <= 100.0 + 1e-9);
        if (i + 1 < ranked.size()) {
            CHECK(!isBetterRanking(ranked[i + 1], ranked[i]));
        }
    }

    clearList(r.head, r.tail);
    std::cout << "[CASE] ranking dataset 30 record + urutan + S done\n";
}

static void testNonValidDoNotAffectScores() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok);
    if (!r.ok) return;

    std::string note;
    std::vector<Candidate> before = buildRanking(r.head, note);

    // Tambah record non-VALID dengan nilai ekstrem dan sentinel skor.
    Candidate inc;
    inc.id = "INC_X";
    inc.namaUsaha = ""; // kosong => DATA_INCOMPLETE
    inc.jumlahPenjualan = 1e9;
    inc.pertumbuhanPenjualan = 1e9;
    inc.frekuensiTransaksi = 1000000;
    inc.pendapatan = 1e9;
    inc.totalBiaya = 1.0;
    inc.skorM1 = 11.0; inc.skorM2 = 22.0; inc.skorAkhir = 33.0;
    appendNode(r.head, r.tail, createNode(validateAndDerive(inc)));

    Candidate inv;
    inv.id = "INV_X";
    inv.namaUsaha = "INV";
    inv.jumlahPenjualan = -1e9; // di luar rentang => INVALID
    inv.pertumbuhanPenjualan = -1e9;
    inv.frekuensiTransaksi = 999999;
    inv.pendapatan = 1e9;
    inv.totalBiaya = 0.0; // juga memicu INVALID
    inv.skorM1 = 44.0; inv.skorM2 = 55.0; inv.skorAkhir = 66.0;
    appendNode(r.head, r.tail, createNode(validateAndDerive(inv)));

    CHECK(findNodeById(r.head, "INC_X")->data.status == "DATA_INCOMPLETE");
    CHECK(findNodeById(r.head, "INV_X")->data.status == "INVALID");

    std::string note2;
    std::vector<Candidate> after = buildRanking(r.head, note2);
    CHECK(after.size() == 30); // tetap 30: non-VALID tidak masuk ranking
    for (size_t i = 0; i < after.size(); ++i) {
        CHECK(after[i].id != "INC_X");
        CHECK(after[i].id != "INV_X");
    }
    CHECK(findNodeById(r.head, "INC_X")->data.skorAkhir == 33.0);
    CHECK(findNodeById(r.head, "INV_X")->data.skorAkhir == 66.0);

    // Min/max tidak berubah: skor semua record lama identik sebelum/sesudah penambahan.
    for (size_t i = 0; i < before.size(); ++i) {
        Node* n = findNodeById(r.head, before[i].id);
        CHECK(n != nullptr);
        if (n != nullptr) {
            CHECK(close(n->data.skorM1, before[i].skorM1));
            CHECK(close(n->data.skorM2, before[i].skorM2));
            CHECK(close(n->data.skorAkhir, before[i].skorAkhir));
        }
    }

    clearList(r.head, r.tail);
    std::cout << "[CASE] non-VALID excluded + min/max unchanged done\n";
}

static void testSafeInput() {
    int v = -1;
    std::istringstream s1("abc\n");
    CHECK(readMenuChoice(s1, 0, 12, v) == ReadStatus::INVALID);
    std::istringstream s2("\n");
    CHECK(readMenuChoice(s2, 0, 12, v) == ReadStatus::INVALID);       // string kosong
    std::istringstream s3("99\n");
    CHECK(readMenuChoice(s3, 0, 12, v) == ReadStatus::INVALID);       // di luar rentang
    std::istringstream s4("");
    CHECK(readMenuChoice(s4, 0, 12, v) == ReadStatus::EOF_REACHED);   // EOF
    std::istringstream s5("7\n");
    CHECK(readMenuChoice(s5, 0, 12, v) == ReadStatus::OK && v == 7);
    std::istringstream s5b(" 3 \n");
    CHECK(readMenuChoice(s5b, 0, 12, v) == ReadStatus::OK && v == 3);

    std::string text;
    std::istringstream s6("   \n");
    CHECK(readNonEmptyLine(s6, text) == ReadStatus::INVALID);
    std::istringstream s7("");
    CHECK(readNonEmptyLine(s7, text) == ReadStatus::EOF_REACHED);
    std::istringstream s7b("  Nama UMKM  \n");
    CHECK(readNonEmptyLine(s7b, text) == ReadStatus::OK && text == "Nama UMKM");

    std::string raw;
    std::istringstream s7c(" UMKM999 \n");
    CHECK(readRawLine(s7c, raw) == ReadStatus::OK && raw == " UMKM999 ");

    double d = 0.0;
    std::istringstream s8("abc\n");
    CHECK(readDoubleValue(s8, d) == ReadStatus::INVALID);
    std::istringstream s9("nan\n");
    CHECK(readDoubleValue(s9, d) == ReadStatus::INVALID);
    std::istringstream s10("12.5\n");
    CHECK(readDoubleValue(s10, d) == ReadStatus::OK && close(d, 12.5));
    std::istringstream s11("");
    CHECK(readDoubleValue(s11, d) == ReadStatus::EOF_REACHED);

    int i = 0;
    std::istringstream s12("x\n");
    CHECK(readIntValue(s12, i) == ReadStatus::INVALID);
    std::istringstream s13("4\n");
    CHECK(readIntValue(s13, i) == ReadStatus::OK && i == 4);

    std::cout << "[CASE] safe input (non-angka, kosong, rentang, EOF) done\n";
}

int main() {
    testDatasetRanking();
    testNonValidDoNotAffectScores();
    testSafeInput();
    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
