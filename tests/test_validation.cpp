#include "../src/m1.h"
#include "../src/m2.h"
#include "../src/ranking.h"
#include "../src/scoring.h"
#include "../src/umkm.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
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

static Candidate baseValid(const std::string& id) {
    Candidate c;
    c.id = id;
    c.namaUsaha = "Usaha " + id;
    c.jumlahPenjualan = 100.0;
    c.pertumbuhanPenjualan = 10.0;
    c.frekuensiTransaksi = 20;
    c.pendapatan = 1000000.0;
    c.totalBiaya = 600000.0;
    c.dataOrigin = "MANUAL";
    c.seed = 0;
    return validateAndDerive(c);
}

static void testValidationRules() {
    // id kosong / terlarang
    {
        Candidate c = baseValid("A"); c.id = ""; c = validateAndDerive(c);
        CHECK(c.status == "DATA_INCOMPLETE");
    }
    {
        Candidate c = baseValid("A"); c.id = "U 1"; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
        CHECK(c.catatanStatus.find("karakter terlarang") != std::string::npos);
    }
    {
        Candidate c = baseValid("A"); c.id = "U,1"; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.id = "U\"1"; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    // nama kosong / berkoma
    {
        Candidate c = baseValid("A"); c.namaUsaha = ""; c = validateAndDerive(c);
        CHECK(c.status == "DATA_INCOMPLETE");
    }
    {
        Candidate c = baseValid("A"); c.namaUsaha = "Warung, A"; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
        CHECK(c.catatanStatus.find("koma") != std::string::npos);
    }
    // non-finite
    {
        Candidate c = baseValid("A"); c.pendapatan = std::numeric_limits<double>::quiet_NaN(); c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.totalBiaya = std::numeric_limits<double>::infinity(); c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.jumlahPenjualan = -std::numeric_limits<double>::infinity(); c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    // negatif
    {
        Candidate c = baseValid("A"); c.jumlahPenjualan = -1; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.frekuensiTransaksi = -1; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.pendapatan = -100; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    {
        Candidate c = baseValid("A"); c.totalBiaya = -100; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
    }
    // biaya nol / pendapatan nol
    {
        Candidate c = baseValid("A"); c.totalBiaya = 0; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
        CHECK(c.catatanStatus.find("totalBiaya nol") != std::string::npos);
    }
    {
        Candidate c = baseValid("A"); c.pendapatan = 0; c = validateAndDerive(c);
        CHECK(c.status == "INVALID");
        CHECK(c.catatanStatus.find("pendapatan nol") != std::string::npos);
    }
    // pertumbuhan negatif tetap VALID
    {
        Candidate c = baseValid("A"); c.pertumbuhanPenjualan = -25.5; c = validateAndDerive(c);
        CHECK(c.status == "VALID");
        CHECK(close(c.pertumbuhanPenjualan, -25.5));
    }
    std::cout << "[CASE] aturan validasi dasar done\n";
}

static void testBoundaries() {
    // 0 penjualan, 0 frekuensi = VALID (batas bawah)
    Candidate c = baseValid("B0");
    c.jumlahPenjualan = 0;
    c.frekuensiTransaksi = 0;
    c.pertumbuhanPenjualan = 0;
    c = validateAndDerive(c);
    CHECK(c.status == "VALID");
    CHECK(close(c.jumlahPenjualan, 0.0));
    CHECK(c.frekuensiTransaksi == 0);

    // rugi (keuntungan negatif) tetap VALID
    Candidate r = baseValid("R1");
    r.pendapatan = 500.0; r.totalBiaya = 1000.0;
    r = validateAndDerive(r);
    CHECK(r.status == "VALID");
    CHECK(r.keuntunganBersih < 0.0);
    CHECK(r.efisiensiBiaya < 0.0);
    CHECK(r.marginKeuntungan < 0.0);
    std::cout << "[CASE] batas (0 penjualan/frekuensi, rugi valid) done\n";
}

static void testSingleValidAll50() {
    Node* head = nullptr; Node* tail = nullptr;
    Candidate c = baseValid("ONLY");
    std::string err;
    CHECK(insertNode(head, tail, c, err));
    std::string note;
    std::vector<Candidate> ranked = buildRanking(head, note);
    CHECK(ranked.size() == 1);
    CHECK(close(ranked[0].skorM1, 50.0));
    CHECK(close(ranked[0].skorM2, 50.0));
    CHECK(close(ranked[0].skorAkhir, 50.0));
    clearList(head, tail);
    std::cout << "[CASE] satu record VALID => semua skor 50 done\n";
}

static void testNoValidRankingAndScoring() {
    Node* head = nullptr; Node* tail = nullptr;
    // DATA_INCOMPLETE
    Candidate inc = baseValid("INC1"); inc.namaUsaha = ""; inc = validateAndDerive(inc);
    // INVALID
    Candidate inv = baseValid("INV1"); inv.totalBiaya = 0; inv = validateAndDerive(inv);
    appendNode(head, tail, createNode(inc));
    appendNode(head, tail, createNode(inv));
    CHECK(countNodes(head) == 2);

    std::string note;
    std::vector<Candidate> ranked = buildRanking(head, note);
    CHECK(ranked.empty());
    CHECK(note.find("Tidak ada record VALID") != std::string::npos);

    // skor tidak berubah/dihitung untuk non-valid (tetap 0 default, tidak crash)
    CHECK(findNodeById(head, "INC1")->data.status == "DATA_INCOMPLETE");
    CHECK(findNodeById(head, "INV1")->data.status == "INVALID");

    clearList(head, tail);
    std::cout << "[CASE] semua record non-VALID => ranking kosong done\n";
}

static void testEmptyList() {
    Node* head = nullptr;
    std::string note;
    computeAllScores(head, note);
    CHECK(note.find("Tidak ada record VALID") != std::string::npos);
    std::vector<Candidate> ranked = buildRanking(head, note);
    CHECK(ranked.empty());
    // tidak crash; fungsi search pada list kosong
    CHECK(findNodeById(head, "X") == nullptr);
    CHECK(countNodes(head) == 0);
    std::cout << "[CASE] list kosong untuk ranking/skor done\n";
}

static void testMinMaxEqualIndicator() {
    // dua record VALID dengan nilai indikator identik => min==max => skor indikator 50
    Node* head = nullptr; Node* tail = nullptr;
    Candidate a = baseValid("A"); a.jumlahPenjualan = 100; a.pertumbuhanPenjualan = 5; a.frekuensiTransaksi = 10;
    a.pendapatan = 1000; a.totalBiaya = 500; a = validateAndDerive(a);
    Candidate b = baseValid("B"); b.jumlahPenjualan = 100; b.pertumbuhanPenjualan = 5; b.frekuensiTransaksi = 10;
    b.pendapatan = 1000; b.totalBiaya = 500; b = validateAndDerive(b);
    appendNode(head, tail, createNode(a));
    appendNode(head, tail, createNode(b));

    std::string note;
    computeAllScores(head, note);
    Node* na = findNodeById(head, "A");
    Node* nb = findNodeById(head, "B");
    CHECK(na != nullptr && nb != nullptr);
    if (na && nb) {
        CHECK(close(na->data.skorM1, 50.0));
        CHECK(close(nb->data.skorM1, 50.0));
        CHECK(close(na->data.skorM2, 50.0));
        CHECK(close(nb->data.skorM2, 50.0));
        CHECK(close(na->data.skorAkhir, 50.0));
        CHECK(close(nb->data.skorAkhir, 50.0));
    }
    clearList(head, tail);
    std::cout << "[CASE] min==max => skor 50 untuk semua record pada indikator done\n";
}

static double refNorm(double x, double minv, double maxv) {
    if (maxv == minv) return 50.0;
    return 100.0 * (x - minv) / (maxv - minv);
}

static void testDataset30RecalcIndependent() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok);
    CHECK(r.count == 30);
    if (!r.ok) { clearList(r.head, r.tail); return; }

    // ambil min/max manual (independen) untuk semua record VALID
    bool have = false;
    double minJ=0,maxJ=0,minT=0,maxT=0,minF=0,maxF=0;
    double minU=0,maxU=0,minE=0,maxE=0,minM=0,maxM=0;
    Node* cur = r.head;
    while (cur) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            double f = static_cast<double>(c.frekuensiTransaksi);
            if (!have) {
                minJ=maxJ=c.jumlahPenjualan; minT=maxT=c.pertumbuhanPenjualan; minF=maxF=f;
                minU=maxU=c.keuntunganBersih; minE=maxE=c.efisiensiBiaya; minM=maxM=c.marginKeuntungan;
                have = true;
            } else {
                if (c.jumlahPenjualan < minJ) minJ=c.jumlahPenjualan;
                if (c.jumlahPenjualan > maxJ) maxJ=c.jumlahPenjualan;
                if (c.pertumbuhanPenjualan < minT) minT=c.pertumbuhanPenjualan;
                if (c.pertumbuhanPenjualan > maxT) maxT=c.pertumbuhanPenjualan;
                if (f < minF) minF=f;
                if (f > maxF) maxF=f;
                if (c.keuntunganBersih < minU) minU=c.keuntunganBersih;
                if (c.keuntunganBersih > maxU) maxU=c.keuntunganBersih;
                if (c.efisiensiBiaya < minE) minE=c.efisiensiBiaya;
                if (c.efisiensiBiaya > maxE) maxE=c.efisiensiBiaya;
                if (c.marginKeuntungan < minM) minM=c.marginKeuntungan;
                if (c.marginKeuntungan > maxM) maxM=c.marginKeuntungan;
            }
        }
        cur = cur->next;
    }
    CHECK(have);

    std::string note;
    computeAllScores(r.head, note);
    CHECK(note.find("30 record VALID") != std::string::npos);

    int validCount = 0;
    cur = r.head;
    while (cur) {
        const Candidate& c = cur->data;
        if (c.status == "VALID") {
            ++validCount;
            double sJ = refNorm(c.jumlahPenjualan, minJ, maxJ);
            double sT = refNorm(c.pertumbuhanPenjualan, minT, maxT);
            double sF = refNorm(static_cast<double>(c.frekuensiTransaksi), minF, maxF);
            double sU = refNorm(c.keuntunganBersih, minU, maxU);
            double sE = refNorm(c.efisiensiBiaya, minE, maxE);
            double sM = refNorm(c.marginKeuntungan, minM, maxM);
            double m1 = 0.50*sJ + 0.30*sT + 0.20*sF;
            double m2 = 0.50*sU + 0.30*sE + 0.20*sM;
            double s  = 0.50*m1 + 0.50*m2;
            CHECK(close(c.skorM1, m1));
            CHECK(close(c.skorM2, m2));
            CHECK(close(c.skorAkhir, s));
        }
        cur = cur->next;
    }
    CHECK(validCount == 30);
    clearList(r.head, r.tail);
    std::cout << "[CASE] dataset 30 record dihitung ulang independen done\n";
}

static void testLoadMalformedFixtures() {
    // malformed files should fail with line number and no partial list
    const char* bads[] = {
        "data/test_fixtures/malformed_bad_number.csv",
        "data/test_fixtures/malformed_columns.csv",
        "data/test_fixtures/malformed_nan.csv",
        "data/test_fixtures/malformed_inf.csv",
        "data/test_fixtures/malformed_overflow.csv",
        "data/test_fixtures/malformed_bad_id.csv"
    };
    for (const char* p : bads) {
        LoadResult r = loadCsvTransactional(p);
        CHECK(!r.ok);
        CHECK(r.head == nullptr);
        CHECK(r.count == 0);
        CHECK(r.errorLine > 0);
        CHECK(!r.errorMessage.empty());
    }
    std::cout << "[CASE] malformed fixtures gagal + line number + no partial done\n";
}

static void testMixedFixtureLoads() {
    LoadResult r = loadCsvTransactional("data/test_fixtures/mixed_valid_incomplete_invalid.csv");
    CHECK(r.ok);
    CHECK(r.count == 9);
    if (!r.ok) { clearList(r.head, r.tail); return; }
    int valid=0, inc=0, inv=0;
    Node* cur = r.head;
    while (cur) {
        if (cur->data.status == "VALID") ++valid;
        else if (cur->data.status == "DATA_INCOMPLETE") ++inc;
        else if (cur->data.status == "INVALID") ++inv;
        cur = cur->next;
    }
    CHECK(valid == 1);
    CHECK(inc == 2);
    CHECK(inv == 6);
    clearList(r.head, r.tail);
    std::cout << "[CASE] fixture campuran VALID/DATA_INCOMPLETE/INVALID dimuat done\n";
}

int main() {
    testValidationRules();
    testBoundaries();
    testSingleValidAll50();
    testNoValidRankingAndScoring();
    testEmptyList();
    testMinMaxEqualIndicator();
    testDataset30RecalcIndependent();
    testLoadMalformedFixtures();
    testMixedFixtureLoads();

    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
