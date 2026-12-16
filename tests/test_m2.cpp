#include "../src/umkm.h"
#include "../src/m2.h"
#include "../src/scoring.h"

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

// Record dibuat lewat validateAndDerive agar field turunan konsisten dengan tahap 04.
static Candidate makeDerived(const std::string& id, double pendapatan, double totalBiaya,
                             double skorM2Awal = 0.0) {
    Candidate c;
    c.id = id;
    c.namaUsaha = id;
    c.jumlahPenjualan = 10.0;
    c.pertumbuhanPenjualan = 1.0;
    c.frekuensiTransaksi = 2;
    c.pendapatan = pendapatan;
    c.totalBiaya = totalBiaya;
    c.skorM2 = skorM2Awal; // sentinel untuk mengecek "tidak diubah"
    return validateAndDerive(c);
}

static void testNormalizeAndConversions() {
    CHECK(close(normalizeBenefit(10.0, 10.0, 30.0), 0.0));   // minimum
    CHECK(close(normalizeBenefit(30.0, 10.0, 30.0), 100.0)); // maksimum
    CHECK(close(normalizeBenefit(20.0, 10.0, 30.0), 50.0));  // tengah
    CHECK(close(normalizeBenefit(7.0, 7.0, 7.0), 50.0));     // rentang nol

    CHECK(close(scoreKeuntunganBersih(20.0, 10.0, 30.0), 50.0));
    CHECK(close(scoreEfisiensiBiaya(30.0, 10.0, 30.0), 100.0));
    CHECK(close(scoreMargin(10.0, 10.0, 30.0), 0.0));
    CHECK(close(scoreKeuntunganBersih(5.0, 5.0, 5.0), 50.0));
    std::cout << "[CASE] normalize BENEFIT + konversi per indikator done\n";
}

static void testWeights() {
    CHECK(m2WeightsAreValid());
    CHECK(close(M2_WEIGHT_KEUNTUNGAN_BERSIH, 0.50));
    CHECK(close(M2_WEIGHT_EFISIENSI_BIAYA, 0.30));
    CHECK(close(M2_WEIGHT_MARGIN, 0.20));
    CHECK(close(M2_TOTAL_WEIGHT, 1.0)); // total 100%
    std::cout << "[CASE] bobot M2 total 100% done\n";
}

static void testManualFourRecords() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeDerived("A", 1000.0, 500.0)));
    appendNode(head, tail, createNode(makeDerived("B", 1000.0, 800.0)));
    appendNode(head, tail, createNode(makeDerived("C", 1000.0, 600.0)));
    appendNode(head, tail, createNode(makeDerived("D", 1000.0, 900.0)));

    computeM2Scores(head);

    /*
     * Hitungan manual (4 record VALID, pendapatan semua 1000):
     * A: ku=500, eff=100, mar=50        (biaya 500)
     * B: ku=200, eff=25,  mar=20        (biaya 800)
     * C: ku=400, eff=66.666666..., mar=40 (biaya 600)
     * D: ku=100, eff=11.111111..., mar=10 (biaya 900)
     * min/max: ku [100,500], eff [11.1111...,100], mar [10,50].
     * A: sKu=100, sEff=100,   sMar=100 -> 100
     * B: sKu=25,  sEff=15.625, sMar=25  -> 0.5*25 + 0.3*15.625 + 0.2*25 = 22.1875
     * C: sKu=75,  sEff=62.5,  sMar=75  -> 0.5*75 + 0.3*62.5 + 0.2*75 = 71.25
     * D: sKu=0,   sEff=0,     sMar=0   -> 0
     */
    CHECK(close(findNodeById(head, "A")->data.skorM2, 100.0));
    CHECK(close(findNodeById(head, "B")->data.skorM2, 22.1875));
    CHECK(close(findNodeById(head, "C")->data.skorM2, 71.25));
    CHECK(close(findNodeById(head, "D")->data.skorM2, 0.0));

    clearList(head, tail);
    std::cout << "[CASE] manual 4-record example done\n";
}

static void testRugiNegativeStillValid() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeDerived("RUGI1", 500.0, 1000.0)));
    appendNode(head, tail, createNode(makeDerived("RUGI2", 800.0, 1000.0)));
    appendNode(head, tail, createNode(makeDerived("UNTUNG", 1500.0, 1000.0)));

    Candidate rugi1 = validateAndDerive(makeDerived("RUGI1", 500.0, 1000.0));
    CHECK(rugi1.status == "VALID"); // rugi tetap VALID
    CHECK(close(rugi1.keuntunganBersih, -500.0));
    CHECK(close(rugi1.efisiensiBiaya, -50.0));
    CHECK(close(rugi1.marginKeuntungan, -100.0));

    computeM2Scores(head);

    /*
     * ku [-500, 500], eff [-50, 50], mar [-100, 33.3333...].
     * RUGI1: sKu=0,   sEff=0,    sMar=0     -> M2 = 0
     * RUGI2: sKu=30,  sEff=30,   sMar=56.25 -> M2 = 15 + 9 + 11.25 = 35.25
     * UNTUNG: sKu=100, sEff=100, sMar=100   -> M2 = 100
     */
    CHECK(close(findNodeById(head, "RUGI1")->data.skorM2, 0.0));
    CHECK(close(findNodeById(head, "RUGI2")->data.skorM2, 35.25));
    CHECK(close(findNodeById(head, "UNTUNG")->data.skorM2, 100.0));
    CHECK(findNodeById(head, "RUGI1")->data.status == "VALID");
    CHECK(findNodeById(head, "RUGI2")->data.status == "VALID");
    CHECK(findNodeById(head, "RUGI1")->data.skorM2 < findNodeById(head, "UNTUNG")->data.skorM2);

    clearList(head, tail);
    std::cout << "[CASE] rugi/negatif VALID + skor benar done\n";
}

static void testNonValidIgnored() {
    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeDerived("A", 1000.0, 500.0)));
    appendNode(head, tail, createNode(makeDerived("B", 1000.0, 800.0)));
    appendNode(head, tail, createNode(makeDerived("ZERO_BIAYA", 1000.0, 0.0, 333.333)));
    appendNode(head, tail, createNode(makeDerived("ZERO_PEND", 0.0, 100.0, -5.5)));

    Candidate incomplete = makeDerived("INCOMPLETE", 999999.0, 1.0, 77.7);
    incomplete.namaUsaha = "";
    incomplete = validateAndDerive(incomplete);
    appendNode(head, tail, createNode(incomplete));

    CHECK(findNodeById(head, "ZERO_BIAYA")->data.status == "INVALID");
    CHECK(findNodeById(head, "ZERO_PEND")->data.status == "INVALID");
    CHECK(findNodeById(head, "INCOMPLETE")->data.status == "DATA_INCOMPLETE");

    computeM2Scores(head);

    // Hanya A dan B yang menentukan min/max: ku [200,500], eff [25,100], mar [20,50].
    // A: semua skor 100 -> M2=100; B: semua skor 0 -> M2=0.
    CHECK(close(findNodeById(head, "A")->data.skorM2, 100.0));
    CHECK(close(findNodeById(head, "B")->data.skorM2, 0.0));
    CHECK(findNodeById(head, "ZERO_BIAYA")->data.skorM2 == 333.333);
    CHECK(findNodeById(head, "ZERO_PEND")->data.skorM2 == -5.5);
    CHECK(findNodeById(head, "INCOMPLETE")->data.skorM2 == 77.7);

    clearList(head, tail);
    std::cout << "[CASE] INVALID/DATA_INCOMPLETE diabaikan + tidak diubah done\n";
}

static void testSingleValidAndNoValid() {
    computeM2Scores(nullptr); // list kosong: tidak crash

    Node* one = nullptr;
    Node* oneTail = nullptr;
    appendNode(one, oneTail, createNode(makeDerived("ONLY", 1234.5, 432.1)));
    computeM2Scores(one);
    Node* n = findNodeById(one, "ONLY");
    CHECK(n != nullptr);
    if (n != nullptr) CHECK(close(n->data.skorM2, 50.0)); // semua indikator max==min
    clearList(one, oneTail);

    Node* head = nullptr;
    Node* tail = nullptr;
    appendNode(head, tail, createNode(makeDerived("INC", 1000.0, 0.0, 12.5)));
    appendNode(head, tail, createNode(makeDerived("INV", 0.0, 100.0, -7.25)));
    computeM2Scores(head);
    CHECK(findNodeById(head, "INC")->data.skorM2 == 12.5);
    CHECK(findNodeById(head, "INV")->data.skorM2 == -7.25);
    clearList(head, tail);

    std::cout << "[CASE] satu VALID => 50; tanpa VALID tidak mengubah done\n";
}

// Hitung ulang independen (tidak memanggil modul M2) untuk verifikasi dataset.
static double referenceM2For(Node* head, const std::string& id) {
    bool have = false;
    double mu = 0.0, MU = 0.0, me = 0.0, ME = 0.0, mm = 0.0, MM = 0.0;
    Node* p = head;
    while (p != nullptr) {
        if (p->data.status == "VALID") {
            const Candidate& c = p->data;
            if (!have) {
                mu = MU = c.keuntunganBersih;
                me = ME = c.efisiensiBiaya;
                mm = MM = c.marginKeuntungan;
                have = true;
            } else {
                if (c.keuntunganBersih < mu) mu = c.keuntunganBersih;
                if (c.keuntunganBersih > MU) MU = c.keuntunganBersih;
                if (c.efisiensiBiaya < me) me = c.efisiensiBiaya;
                if (c.efisiensiBiaya > ME) ME = c.efisiensiBiaya;
                if (c.marginKeuntungan < mm) mm = c.marginKeuntungan;
                if (c.marginKeuntungan > MM) MM = c.marginKeuntungan;
            }
        }
        p = p->next;
    }
    if (!have) return -1.0;

    p = head;
    while (p != nullptr) {
        if (p->data.status == "VALID" && p->data.id == id) {
            const Candidate& c = p->data;
            const double su = (MU == mu) ? 50.0 : 100.0 * (c.keuntunganBersih - mu) / (MU - mu);
            const double se = (ME == me) ? 50.0 : 100.0 * (c.efisiensiBiaya - me) / (ME - me);
            const double sm = (MM == mm) ? 50.0 : 100.0 * (c.marginKeuntungan - mm) / (MM - mm);
            return 0.50 * su + 0.30 * se + 0.20 * sm;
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

    computeM2Scores(r.head);

    int validCount = 0;
    int rugiCount = 0;
    Node* bestProfit = nullptr; // record untung dengan skorM2 tertinggi
    Node* worstRugiScore = nullptr;
    Node* p = r.head;
    while (p != nullptr) {
        const Candidate& c = p->data;
        if (c.status == "VALID") {
            ++validCount;
            CHECK(c.skorM2 >= -1e-9 && c.skorM2 <= 100.0 + 1e-9);
            CHECK(close(c.skorM2, referenceM2For(r.head, c.id))); // hitung ulang independen
            if (c.keuntunganBersih < 0.0) {
                ++rugiCount;
                if (worstRugiScore == nullptr || c.skorM2 > worstRugiScore->data.skorM2) {
                    worstRugiScore = p;
                }
            } else if (c.keuntunganBersih > 0.0) {
                if (bestProfit == nullptr || c.skorM2 > bestProfit->data.skorM2) bestProfit = p;
            }
        }
        p = p->next;
    }
    CHECK(validCount == 30);
    CHECK(rugiCount == 8); // dataset seed 42: 8 record rugi, tetap VALID

    if (bestProfit != nullptr && worstRugiScore != nullptr) {
        CHECK(bestProfit->data.status == "VALID");
        CHECK(worstRugiScore->data.status == "VALID");
        CHECK(bestProfit->data.keuntunganBersih > 0.0);
        CHECK(worstRugiScore->data.keuntunganBersih < 0.0);
        // Skor rugi tertinggi pun tetap di bawah record untung terbaik (BENEFIT).
        CHECK(worstRugiScore->data.skorM2 < bestProfit->data.skorM2 - 1e-9);
    }

    clearList(r.head, r.tail);
    std::cout << "[CASE] dataset 30 record: skorM2 0..100, hitung ulang, 8 rugi < untung terbaik done\n";
}

int main() {
    testNormalizeAndConversions();
    testWeights();
    testManualFourRecords();
    testRugiNegativeStillValid();
    testNonValidIgnored();
    testSingleValidAndNoValid();
    testDatasetSynthetic();
    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
