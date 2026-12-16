#include "../src/umkm.h"
#include "../src/m1.h"

#include <cmath>
#include <iostream>
#include <string>

static int g_fail = 0;

#define CHECK(expr) do { \
    bool _ok = static_cast<bool>(expr); \
    if (!_ok) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " " << #expr << "\n"; \
        ++g_fail; \
    } \
} while(0)

static bool close(double a, double b) {
    return std::fabs(a - b) <= 1e-9;
}

static Candidate makeM1(const std::string& id, const std::string& status,
                        double jual, double tumbuh, int freq, double skorM1 = 0.0) {
    Candidate c;
    c.id = id;
    c.namaUsaha = id;
    c.jumlahPenjualan = jual;
    c.pertumbuhanPenjualan = tumbuh;
    c.frekuensiTransaksi = freq;
    c.status = status;
    c.skorM1 = skorM1; // nilai awal/sentinel untuk cek "tidak diubah"
    return c;
}

static void testNormalizeAndConversions() {
    // BENEFIT: minimum -> 0, maksimum -> 100, tengah -> 50.
    CHECK(close(normalizeBenefit(10.0, 10.0, 30.0), 0.0));
    CHECK(close(normalizeBenefit(30.0, 10.0, 30.0), 100.0));
    CHECK(close(normalizeBenefit(20.0, 10.0, 30.0), 50.0));
    // Rentang nol: semua skor 50, tanpa pembagian nol.
    CHECK(close(normalizeBenefit(7.0, 7.0, 7.0), 50.0));

    // Fungsi konversi per indikator (masing-masing menerima x, min, max).
    CHECK(close(scoreJumlahPenjualan(20.0, 10.0, 30.0), 50.0));
    CHECK(close(scorePertumbuhan(-5.0, -10.0, 10.0), 25.0)); // negatif tetap BENEFIT
    CHECK(close(scoreFrekuensi(15.0, 5.0, 25.0), 50.0));
    CHECK(close(scoreJumlahPenjualan(5.0, 5.0, 5.0), 50.0));
    std::cout << "[CASE] normalize BENEFIT + konversi per indikator done\n";
}

static void testWeights() {
    CHECK(m1WeightsAreValid());
    CHECK(close(M1_WEIGHT_JUMLAH_PENJUALAN, 0.50));
    CHECK(close(M1_WEIGHT_PERTUMBUHAN, 0.30));
    CHECK(close(M1_WEIGHT_FREKUENSI, 0.20));
    CHECK(close(M1_TOTAL_WEIGHT, 1.0)); // total 100%
    std::cout << "[CASE] bobot M1 total 100% done\n";
}

static void testManualMixedStatus() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeM1("V1", "VALID", 100.0, 10.0, 20)));
    appendNode(head, tail, createNode(makeM1("V2", "VALID", 200.0, -10.0, 10)));
    appendNode(head, tail, createNode(makeM1("V3", "VALID", 150.0, 0.0, 30)));
    appendNode(head, tail, createNode(makeM1("V4", "VALID", 150.0, 5.0, 20)));
    // Non-VALID memakai nilai ekstrem + sentinel skor; harus diabaikan dan tidak diubah.
    appendNode(head, tail, createNode(makeM1("INC", "DATA_INCOMPLETE", 1000.0, 1000.0, 1000, 123.456)));
    appendNode(head, tail, createNode(makeM1("INV", "INVALID", -9999.0, -9999.0, 9999, 789.123)));

    computeM1Scores(head);

    /*
     * Hitungan manual (hanya 4 record VALID):
     * min/max JUAL = [100, 200]; TUMBUH = [-10, 10]; FREQ = [10, 30].
     * skor = 100*(x-min)/(max-min); M1 = 0.50*sJual + 0.30*sTumbuh + 0.20*sFreq.
     * V1 (100,  10, 20): sJual=0,   sTumbuh=100, sFreq=50  -> 0 + 30 + 10 = 40.0
     * V2 (200, -10, 10): sJual=100, sTumbuh=0,   sFreq=0   -> 50 + 0 + 0  = 50.0
     * V3 (150,   0, 30): sJual=50,  sTumbuh=50,  sFreq=100 -> 25 + 15 + 20 = 60.0
     * V4 (150,   5, 20): sJual=50,  sTumbuh=75,  sFreq=50  -> 25 + 22.5 + 10 = 57.5
     */
    CHECK(close(findNodeById(head, "V1")->data.skorM1, 40.0));
    CHECK(close(findNodeById(head, "V2")->data.skorM1, 50.0));
    CHECK(close(findNodeById(head, "V3")->data.skorM1, 60.0));
    CHECK(close(findNodeById(head, "V4")->data.skorM1, 57.5));
    CHECK(findNodeById(head, "INC")->data.skorM1 == 123.456);
    CHECK(findNodeById(head, "INV")->data.skorM1 == 789.123);

    clearList(head, tail);
    std::cout << "[CASE] manual 4-record example + non-VALID unaffected done\n";
}

static void testSingleValidAllEqual() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeM1("ONLY", "VALID", 7.0, -3.0, 4)));

    computeM1Scores(head);

    // Satu record VALID => semua indikator max == min => 50,50,50 => M1 = 50.
    Node* n = findNodeById(head, "ONLY");
    CHECK(n != nullptr);
    if (n != nullptr) CHECK(close(n->data.skorM1, 50.0));

    clearList(head, tail);
    std::cout << "[CASE] single VALID (all max==min) => M1 50 done\n";
}

static void testNegativeGrowthAndEqualIndicators() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeM1("NEG", "VALID", 10.0, -20.0, 1)));
    appendNode(head, tail, createNode(makeM1("POS", "VALID", 10.0, 0.0, 1)));

    computeM1Scores(head);

    // JUAL dan FREQ identik pada kedua record => skor 50 untuk keduanya.
    // TUMBUH min=-20, max=0 => NEG=0, POS=100.
    // NEG = 0.5*50 + 0.3*0   + 0.2*50 = 35
    // POS = 0.5*50 + 0.3*100 + 0.2*50 = 65
    CHECK(close(findNodeById(head, "NEG")->data.skorM1, 35.0));
    CHECK(close(findNodeById(head, "POS")->data.skorM1, 65.0));
    CHECK(findNodeById(head, "NEG")->data.status == "VALID"); // negatif tetap valid

    clearList(head, tail);
    std::cout << "[CASE] negative growth + per-indicator max==min done\n";
}

static void testNoValidRecords() {
    computeM1Scores(nullptr); // list kosong: tidak crash

    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeM1("INC", "DATA_INCOMPLETE", 100.0, 1.0, 2, 12.5)));
    appendNode(head, tail, createNode(makeM1("INV", "INVALID", 100.0, 1.0, 2, -7.25)));

    computeM1Scores(head);

    CHECK(findNodeById(head, "INC")->data.skorM1 == 12.5);
    CHECK(findNodeById(head, "INV")->data.skorM1 == -7.25);

    clearList(head, tail);
    std::cout << "[CASE] no VALID records leaves data unchanged done\n";
}

// Referensi independen (bukan memanggil modul M1) untuk verifikasi dataset.
static double referenceM1For(Node* head, const std::string& id) {
    bool have = false;
    double mj = 0.0, MJ = 0.0, mt = 0.0, MT = 0.0, mf = 0.0, MF = 0.0;
    Node* p = head;
    while (p != nullptr) {
        if (p->data.status == "VALID") {
            const Candidate& c = p->data;
            const double f = static_cast<double>(c.frekuensiTransaksi);
            if (!have) {
                mj = MJ = c.jumlahPenjualan;
                mt = MT = c.pertumbuhanPenjualan;
                mf = MF = f;
                have = true;
            } else {
                if (c.jumlahPenjualan < mj) mj = c.jumlahPenjualan;
                if (c.jumlahPenjualan > MJ) MJ = c.jumlahPenjualan;
                if (c.pertumbuhanPenjualan < mt) mt = c.pertumbuhanPenjualan;
                if (c.pertumbuhanPenjualan > MT) MT = c.pertumbuhanPenjualan;
                if (f < mf) mf = f;
                if (f > MF) MF = f;
            }
        }
        p = p->next;
    }
    if (!have) return -1.0;

    p = head;
    while (p != nullptr) {
        if (p->data.status == "VALID" && p->data.id == id) {
            const Candidate& c = p->data;
            const double sj = (MJ == mj) ? 50.0 : 100.0 * (c.jumlahPenjualan - mj) / (MJ - mj);
            const double st = (MT == mt) ? 50.0
                              : 100.0 * (c.pertumbuhanPenjualan - mt) / (MT - mt);
            const double sf = (MF == mf) ? 50.0
                              : 100.0 * (static_cast<double>(c.frekuensiTransaksi) - mf) / (MF - mf);
            return 0.50 * sj + 0.30 * st + 0.20 * sf;
        }
        p = p->next;
    }
    return -1.0;
}

static void testDatasetSynthetic() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok == true);
    CHECK(r.count == 30);
    CHECK(countNodes(r.head) == 30);
    if (!r.ok) return;

    computeM1Scores(r.head);

    Node* bestJual = nullptr; Node* worstJual = nullptr;
    Node* bestTumbuh = nullptr; Node* worstTumbuh = nullptr;
    Node* bestFreq = nullptr; Node* worstFreq = nullptr;
    int validCount = 0;

    Node* p = r.head;
    while (p != nullptr) {
        const Candidate& c = p->data;
        if (c.status == "VALID") {
            ++validCount;
            CHECK(c.skorM1 >= -1e-9 && c.skorM1 <= 100.0 + 1e-9);
            CHECK(close(c.skorM1, referenceM1For(r.head, c.id))); // hitung ulang independen

            if (bestJual == nullptr || c.jumlahPenjualan > bestJual->data.jumlahPenjualan) bestJual = p;
            if (worstJual == nullptr || c.jumlahPenjualan < worstJual->data.jumlahPenjualan) worstJual = p;
            if (bestTumbuh == nullptr || c.pertumbuhanPenjualan > bestTumbuh->data.pertumbuhanPenjualan) bestTumbuh = p;
            if (worstTumbuh == nullptr || c.pertumbuhanPenjualan < worstTumbuh->data.pertumbuhanPenjualan) worstTumbuh = p;
            if (bestFreq == nullptr || c.frekuensiTransaksi > bestFreq->data.frekuensiTransaksi) bestFreq = p;
            if (worstFreq == nullptr || c.frekuensiTransaksi < worstFreq->data.frekuensiTransaksi) worstFreq = p;
        }
        p = p->next;
    }
    CHECK(validCount == 30); // dataset seed 42 seluruhnya VALID

    if (bestJual != nullptr && worstJual != nullptr && bestTumbuh != nullptr &&
        worstTumbuh != nullptr && bestFreq != nullptr && worstFreq != nullptr) {
        // Nilai ekstrem sesuai dataset sintetis seed 42 (tidak diubah).
        CHECK(bestJual->data.id == "UMKM002");    // jual 500
        CHECK(worstJual->data.id == "UMKM001");   // jual 20
        CHECK(bestTumbuh->data.id == "UMKM002");  // tumbuh 35
        CHECK(worstTumbuh->data.id == "UMKM028"); // tumbuh -22.04
        CHECK(bestFreq->data.id == "UMKM019");    // frekuensi 121
        CHECK(worstFreq->data.id == "UMKM001");   // frekuensi 5

        // BENEFIT: puncak tiap indikator wajar berada di atas dasar indikator yang sama.
        CHECK(bestJual->data.skorM1 > worstJual->data.skorM1);
        CHECK(bestTumbuh->data.skorM1 > worstTumbuh->data.skorM1);
        CHECK(bestFreq->data.skorM1 > worstFreq->data.skorM1);
        CHECK(bestJual->data.skorM1 >= 99.0);  // ~99.827586
        CHECK(worstJual->data.skorM1 <= 2.0);  // ~1.072931
    }

    clearList(r.head, r.tail);
    std::cout << "[CASE] dataset 30 record: skorM1 0..100 + ekstrem wajar done\n";
}

int main() {
    testNormalizeAndConversions();
    testWeights();
    testManualMixedStatus();
    testSingleValidAllEqual();
    testNegativeGrowthAndEqualIndicators();
    testNoValidRecords();
    testDatasetSynthetic();
    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
