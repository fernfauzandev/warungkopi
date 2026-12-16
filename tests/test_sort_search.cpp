#include "../src/umkm.h"
#include "../src/sort_search.h"
#include "../src/ranking.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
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

static Candidate makeCandidate(const std::string& id, const std::string& nama, const std::string& status,
                               double s, double m1, double m2) {
    Candidate c;
    c.id = id;
    c.namaUsaha = nama;
    c.status = status;
    c.skorAkhir = s;
    c.skorM1 = m1;
    c.skorM2 = m2;
    // field lain tidak relevan untuk tes tahap 05 (skor diisi manual)
    return c;
}

static void testSelectionSortEmpty() {
    std::vector<Candidate> arr;
    selectionSortRanking(arr);
    CHECK(arr.empty());
    std::cout << "[CASE] sort empty done\n";
}

static void testSelectionSortOne() {
    std::vector<Candidate> arr;
    arr.push_back(makeCandidate("UMKM001", "Satu", "VALID", 70.0, 60.0, 80.0));
    selectionSortRanking(arr);
    CHECK(arr.size() == 1);
    CHECK(arr[0].id == "UMKM001");
    std::cout << "[CASE] sort one element done\n";
}

static void testSelectionSortReverse() {
    std::vector<Candidate> arr;
    arr.push_back(makeCandidate("A", "A", "VALID", 10.0, 10.0, 10.0));
    arr.push_back(makeCandidate("B", "B", "VALID", 20.0, 20.0, 20.0));
    arr.push_back(makeCandidate("C", "C", "VALID", 30.0, 30.0, 30.0));
    arr.push_back(makeCandidate("D", "D", "VALID", 40.0, 40.0, 40.0));
    selectionSortRanking(arr);
    CHECK(arr[0].id == "D");
    CHECK(arr[1].id == "C");
    CHECK(arr[2].id == "B");
    CHECK(arr[3].id == "A");
    std::cout << "[CASE] sort reverse order done\n";
}

static void testSelectionSortTieBreak() {
    std::vector<Candidate> arr;
    // same skorAkhir, different M1 -> M1 desc
    arr.push_back(makeCandidate("UMKM010", "X", "VALID", 80.0, 70.0, 90.0));
    arr.push_back(makeCandidate("UMKM002", "Y", "VALID", 80.0, 90.0, 70.0));
    // same skorAkhir and M1 -> ID asc
    arr.push_back(makeCandidate("UMKM005", "Z", "VALID", 80.0, 90.0, 70.0));
    arr.push_back(makeCandidate("UMKM001", "W", "VALID", 80.0, 90.0, 70.0));
    // higher score on top
    arr.push_back(makeCandidate("UMKM099", "Top", "VALID", 95.0, 10.0, 10.0));
    // epsilon tie (within 1e-9) should be treated as equal
    arr.push_back(makeCandidate("UMKM003", "Eps", "VALID", 80.0 + 5e-10, 90.0, 70.0));

    selectionSortRanking(arr);
    CHECK(arr.size() == 6);
    CHECK(arr[0].id == "UMKM099"); // highest S
    // next group has S ~ 80.0 (including epsilon) and M1 90.0 for most; UMKM010 has M1 70 so after
    // among S==80,M1==90: UMKM001, UMKM002, UMKM003(eps), UMKM005 by ID asc
    CHECK(arr[1].id == "UMKM001");
    CHECK(arr[2].id == "UMKM002");
    CHECK(arr[3].id == "UMKM003");
    CHECK(arr[4].id == "UMKM005");
    // UMKM010 has same S but lower M1
    CHECK(arr[5].id == "UMKM010");
    std::cout << "[CASE] sort tie-break (M1 desc, ID asc, EPS) done\n";
}

static void testLinearSearch() {
    Node* head = nullptr;
    Node* tail = nullptr;
    // empty
    Node* nf = linearSearchById(head, "X");
    CHECK(nf == nullptr);
    Node* nf2 = linearSearchByNama(head, "X");
    CHECK(nf2 == nullptr);

    Candidate a = makeCandidate("UMKM001", "Bakso", "VALID", 10, 10, 10);
    Candidate b = makeCandidate("UMKM002", "Soto", "VALID", 20, 20, 20);
    Candidate c = makeCandidate("UMKM003", "Mie", "VALID", 30, 30, 30);
    head = createNode(a); tail = head;
    Node* n2 = createNode(b); tail->next = n2; tail = n2;
    Node* n3 = createNode(c); tail->next = n3; tail = n3;

    Node* f1 = linearSearchById(head, "UMKM002");
    CHECK(f1 != nullptr);
    if (f1 != nullptr) CHECK(f1->data.namaUsaha == "Soto");
    Node* fmiss = linearSearchById(head, "UMKM999");
    CHECK(fmiss == nullptr);

    Node* fn = linearSearchByNama(head, "Mie");
    CHECK(fn != nullptr);
    if (fn != nullptr) CHECK(fn->data.id == "UMKM003");
    Node* fnMiss = linearSearchByNama(head, "Nasi");
    CHECK(fnMiss == nullptr);

    // clear manual
    while (head != nullptr) { Node* nx = head->next; delete head; head = nx; }
    tail = nullptr;
    std::cout << "[CASE] linear search (found/not found/empty) done\n";
}

// Record VALID dibuat lewat validateAndDerive agar computeAllScores bisa menghitung
// dari field sumber (jalur buildRanking tidak memakai skor manual).
static Candidate makeDerivedForRanking(const std::string& id, const std::string& nama,
                                       double jual, double tumbuh, int freq,
                                       double pendapatan, double totalBiaya) {
    Candidate c;
    c.id = id;
    c.namaUsaha = nama;
    c.jumlahPenjualan = jual;
    c.pertumbuhanPenjualan = tumbuh;
    c.frekuensiTransaksi = freq;
    c.pendapatan = pendapatan;
    c.totalBiaya = totalBiaya;
    return validateAndDerive(c);
}

static void testBuildRankingFiltersValidAndSorts() {
    Node* head = nullptr; Node* tail = nullptr;
    Candidate a = makeDerivedForRanking("UMKM001", "A", 300, 20, 30, 2000, 500);
    Candidate b = makeDerivedForRanking("UMKM002", "B", 1, 1, 1, 1000, 0); // INVALID (biaya nol)
    Candidate c; c.id = "UMKM003"; c.namaUsaha = ""; c.status = "DATA_INCOMPLETE";
    c.skorAkhir = 88.0; // sentinel: tidak boleh diubah computeAllScores
    Candidate d = makeDerivedForRanking("UMKM004", "D", 200, 10, 20, 1500, 500);
    Candidate e = makeDerivedForRanking("UMKM005", "E", 100, 0, 10, 1200, 600);
    appendNode(head, tail, createNode(a));
    appendNode(head, tail, createNode(b));
    appendNode(head, tail, createNode(c));
    appendNode(head, tail, createNode(d));
    appendNode(head, tail, createNode(e));

    std::string note;
    std::vector<Candidate> ranked = buildRanking(head, note);
    CHECK(b.status == "INVALID");
    CHECK(ranked.size() == 3);
    CHECK(note.find("Skor dihitung untuk 3 record VALID") != std::string::npos);
    CHECK(ranked[0].id == "UMKM001"); // M1 dan M2 tertinggi => S 100
    CHECK(ranked[1].id == "UMKM004");
    CHECK(ranked[2].id == "UMKM005");
    for (size_t i = 0; i < ranked.size(); ++i) {
        CHECK(std::fabs(ranked[i].skorAkhir -
                        (0.50 * ranked[i].skorM1 + 0.50 * ranked[i].skorM2)) < 1e-9);
    }
    CHECK(ranked[0].skorAkhir > ranked[1].skorAkhir);
    CHECK(ranked[1].skorAkhir > ranked[2].skorAkhir);
    CHECK(findNodeById(head, "UMKM002")->data.skorAkhir == 0.0); // non-VALID tidak diubah
    CHECK(findNodeById(head, "UMKM003")->data.skorAkhir == 88.0);
    clearList(head, tail);
    std::cout << "[CASE] buildRanking compute-real + filter + sort done\n";
}

static void testCallStackChain() {
    // Rantai nyata di aplikasi: main() -> runMenu() -> showRanking() -> buildRanking() -> computeAllScores().
    // Di tes ini showRanking() dipanggil langsung agar tidak memblock input interaktif.
    Node* head = nullptr; Node* tail = nullptr;
    appendNode(head, tail, createNode(makeDerivedForRanking("UMKM001", "Alpha", 100, 5, 10, 1000, 500)));
    appendNode(head, tail, createNode(makeDerivedForRanking("UMKM002", "Beta", 200, -5, 20, 1500, 600)));
    std::cout << "[CASE] call stack demo output begin\n";
    showRanking(head); // showRanking -> buildRanking -> computeAllScores -> computeM1Scores/M2Scores
    std::cout << "[CASE] call stack demo output end\n";
    clearList(head, tail);
    std::cout << "[CASE] call stack chain invoked done\n";
}

static void testSelectionSortRandomProperty() {
    // Uji properti: 200 putaran acak (seed tetap), n 0..40.
    std::srand(42);
    for (int t = 0; t < 200; ++t) {
        const int n = std::rand() % 41; // 0..40
        std::vector<Candidate> arr;
        arr.reserve(static_cast<size_t>(n));
        for (int i = 0; i < n; ++i) {
            Candidate c;
            c.id = "ID" + std::to_string(std::rand() % 1000);
            c.namaUsaha = "U" + std::to_string(i);
            c.status = "VALID";
            // skor acak, termasuk nilai yang bisa memicu tie/EPS
            c.skorAkhir = static_cast<double>(std::rand() % 1000) / 10.0;
            c.skorM1 = static_cast<double>(std::rand() % 1000) / 10.0;
            c.skorM2 = static_cast<double>(std::rand() % 1000) / 10.0;
            arr.push_back(c);
        }
        std::vector<Candidate> sortedArr = arr;
        selectionSortRanking(sortedArr);
        CHECK(sortedArr.size() == arr.size());
        for (size_t i = 0; i + 1 < sortedArr.size(); ++i) {
            // Urutan harus non-menaik menurut kriteria ranking (tidak ada elemen setelah
            // yang lebih baik dari elemen sebelumnya).
            CHECK(!isBetterRanking(sortedArr[i + 1], sortedArr[i]));
        }
    }
    std::cout << "[CASE] sort random property (200 runs, n 0..40) done\n";
}

int main() {
    // Di aplikasi, main() -> runMenu() -> showRanking(); di tes ini showRanking() dipanggil langsung.
    testSelectionSortEmpty();
    testSelectionSortOne();
    testSelectionSortReverse();
    testSelectionSortTieBreak();
    testSelectionSortRandomProperty();
    testLinearSearch();
    testBuildRankingFiltersValidAndSorts();
    testCallStackChain();
    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
