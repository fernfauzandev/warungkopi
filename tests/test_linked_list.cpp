#include "../src/umkm.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

static int g_fail = 0;

#define CHECK(expr) do { \
    bool _ok = static_cast<bool>(expr); \
    if (!_ok) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " " << #expr << "\n"; \
        ++g_fail; \
    } \
} while(0)

static Candidate makeValid(const std::string& id, const std::string& name, double jual, double tumbuh, int freq, double pend, double biaya) {
    Candidate c;
    c.id = id;
    c.namaUsaha = name;
    c.jumlahPenjualan = jual;
    c.pertumbuhanPenjualan = tumbuh;
    c.frekuensiTransaksi = freq;
    c.pendapatan = pend;
    c.totalBiaya = biaya;
    c = validateAndDerive(c);
    return c;
}

static void testEmptyList() {
    Node* head = nullptr;
    Node* tail = nullptr;
    CHECK(countNodes(head) == 0);
    CHECK(findNodeById(head, "X") == nullptr);
    std::string err;
    bool del = deleteNodeById(head, tail, "X", err);
    CHECK(del == false);
    CHECK(!err.empty());
    clearList(head, tail);
    CHECK(head == nullptr);
    CHECK(tail == nullptr);
    std::cout << "[CASE] empty list done\n";
}

static void testInsertFindUpdate() {
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    Candidate a = makeValid("UMKM001", "A", 100, 5, 20, 1000000, 800000);
    Candidate b = makeValid("UMKM002", "B", 120, 2, 25, 2000000, 1500000);
    bool insA = insertNode(head, tail, a, err);
    bool insB = insertNode(head, tail, b, err);
    CHECK(insA == true);
    CHECK(insB == true);
    CHECK(countNodes(head) == 2);
    Node* f = findNodeById(head, "UMKM002");
    CHECK(f != nullptr);
    if (f != nullptr) CHECK(f->data.namaUsaha == "B");

    Candidate b2 = makeValid("UMKM002", "B2", 130, 3, 30, 2500000, 1500000);
    bool upd = updateNodeById(head, "UMKM002", b2, err);
    CHECK(upd == true);
    Node* f2 = findNodeById(head, "UMKM002");
    CHECK(f2 != nullptr);
    if (f2 != nullptr) {
        CHECK(f2->data.namaUsaha == "B2");
        CHECK(f2->data.keuntunganBersih == 1000000.0);
    }

    // duplicate
    err.clear();
    Candidate dup = makeValid("UMKM001", "DUP", 1, 1, 1, 100, 50);
    bool insDup = insertNode(head, tail, dup, err);
    CHECK(insDup == false);
    CHECK(countNodes(head) == 2);
    CHECK(err.find("duplikat") != std::string::npos);

    // not found update
    err.clear();
    bool updBad = updateNodeById(head, "NOPE", b2, err);
    CHECK(updBad == false);
    clearList(head, tail);
    std::cout << "[CASE] insert/find/update/duplicate done\n";
}

static void testDeletePositions() {
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    bool i1 = insertNode(head, tail, makeValid("A","A",10,0,1,1000,500), err);
    bool i2 = insertNode(head, tail, makeValid("B","B",10,0,1,1000,500), err);
    bool i3 = insertNode(head, tail, makeValid("C","C",10,0,1,1000,500), err);
    CHECK(i1 && i2 && i3);
    // delete middle
    bool dMid = deleteNodeById(head, tail, "B", err);
    CHECK(dMid == true);
    CHECK(countNodes(head) == 2);
    CHECK(findNodeById(head, "B") == nullptr);
    // delete head
    bool dHead = deleteNodeById(head, tail, "A", err);
    CHECK(dHead == true);
    CHECK(head != nullptr);
    if (head != nullptr) CHECK(head->data.id == "C");
    // delete tail/last remaining
    bool dLast = deleteNodeById(head, tail, "C", err);
    CHECK(dLast == true);
    CHECK(head == nullptr);
    CHECK(tail == nullptr);
    CHECK(countNodes(head) == 0);
    clearList(head, tail);
    std::cout << "[CASE] delete head/middle/tail done\n";
}

static void testLoadValidDataset() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok == true);
    CHECK(r.count == 30);
    CHECK(r.head != nullptr);
    CHECK(countNodes(r.head) == 30);
    clearList(r.head, r.tail);
    std::cout << "[CASE] load 30-row dataset done\n";
}

static void testFixtureInvalidValues() {
    LoadResult r = loadCsvTransactional("data/test_fixtures/invalid_values.csv");
    CHECK(r.ok == true);
    CHECK(r.count == 4);
    CHECK(r.errorLine == -1);
    Node* n1 = findNodeById(r.head, "T001"); // DATA_INCOMPLETE (pertumbuhan kosong)
    CHECK(n1 != nullptr);
    if (n1 != nullptr) CHECK(n1->data.status == "DATA_INCOMPLETE");
    Node* n2 = findNodeById(r.head, "T002"); // totalBiaya 0 -> INVALID
    CHECK(n2 != nullptr);
    if (n2 != nullptr) CHECK(n2->data.status == "INVALID");
    Node* n3 = findNodeById(r.head, "T003"); // pendapatan 0 -> INVALID
    CHECK(n3 != nullptr);
    if (n3 != nullptr) CHECK(n3->data.status == "INVALID");
    Node* n4 = findNodeById(r.head, "T004"); // negative -> INVALID
    CHECK(n4 != nullptr);
    if (n4 != nullptr) CHECK(n4->data.status == "INVALID");
    clearList(r.head, r.tail);
    std::cout << "[CASE] fixture invalid values done\n";
}

static void testMalformedNoPartialLoad() {
    // control: load good data first
    LoadResult good = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(good.ok && good.count == 30);
    clearList(good.head, good.tail);

    LoadResult bad = loadCsvTransactional("data/test_fixtures/malformed_bad_number.csv");
    CHECK(bad.ok == false);
    CHECK(bad.head == nullptr);
    CHECK(bad.count == 0);
    CHECK(bad.errorLine == 3);
    CHECK(bad.errorMessage.find("baris 3") != std::string::npos);

    LoadResult bad2 = loadCsvTransactional("data/test_fixtures/malformed_columns.csv");
    CHECK(bad2.ok == false);
    CHECK(bad2.head == nullptr);
    CHECK(bad2.count == 0);
    CHECK(bad2.errorLine == 2);
    CHECK(bad2.errorMessage.find("baris 2") != std::string::npos);
    std::cout << "[CASE] malformed csv no partial load done\n";
}

static void testDuplicateIdFixture() {
    LoadResult bad = loadCsvTransactional("data/test_fixtures/duplicate_id.csv");
    CHECK(bad.ok == false);
    CHECK(bad.head == nullptr);
    CHECK(bad.count == 0);
    CHECK(bad.errorLine == 3);
    CHECK(bad.errorMessage.find("duplikat") != std::string::npos);
    std::cout << "[CASE] duplicate id fails transactional done\n";
}

static void testMissingFile() {
    LoadResult bad = loadCsvTransactional("data/test_fixtures/nope.csv");
    CHECK(bad.ok == false);
    CHECK(bad.head == nullptr);
    CHECK(!bad.errorMessage.empty());
    std::cout << "[CASE] missing file handled done\n";
}

static void testNanInfOverflow() {
    LoadResult r1 = loadCsvTransactional("data/test_fixtures/malformed_nan.csv");
    CHECK(r1.ok == false);
    CHECK(r1.head == nullptr);
    CHECK(r1.count == 0);
    CHECK(r1.errorLine == 3);
    CHECK(r1.errorMessage.find("baris 3") != std::string::npos);

    LoadResult r2 = loadCsvTransactional("data/test_fixtures/malformed_inf.csv");
    CHECK(r2.ok == false);
    CHECK(r2.head == nullptr);
    CHECK(r2.count == 0);
    CHECK(r2.errorLine == 3);

    LoadResult r3 = loadCsvTransactional("data/test_fixtures/malformed_overflow.csv");
    CHECK(r3.ok == false);
    CHECK(r3.head == nullptr);
    CHECK(r3.count == 0);
    CHECK(r3.errorLine == 3);
    std::cout << "[CASE] nan/inf/overflow rejected done\n";
}

static void testBadIdRejected() {
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    Candidate c = makeValid("U,1", "Aman", 10, 1, 2, 1000, 500);
    bool ins = insertNode(head, tail, c, err);
    CHECK(ins == false);
    CHECK(head == nullptr);
    CHECK(err.find("ID") != std::string::npos || err.find("id") != std::string::npos);

    err.clear();
    Candidate c2 = makeValid("U\"1", "Aman", 10, 1, 2, 1000, 500);
    bool ins2 = insertNode(head, tail, c2, err);
    CHECK(ins2 == false);
    CHECK(head == nullptr);

    err.clear();
    Candidate c3 = makeValid("U 1", "Aman", 10, 1, 2, 1000, 500);
    bool ins3 = insertNode(head, tail, c3, err);
    CHECK(ins3 == false);
    CHECK(head == nullptr);

    LoadResult bad = loadCsvTransactional("data/test_fixtures/malformed_bad_id.csv");
    CHECK(bad.ok == false);
    CHECK(bad.head == nullptr);
    CHECK(bad.count == 0);
    CHECK(bad.errorLine == 2);
    std::cout << "[CASE] bad ID rejected done\n";
}

static void testIdSpacesRejectedAndRoundTrip() {
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    // Spasi di depan/belakang harus ditolak (validasi pada ID mentah, tanpa trim).
    Candidate trail = makeValid("U1 ", "Trail", 10, 1, 2, 1000, 500);
    bool insTrail = insertNode(head, tail, trail, err);
    CHECK(insTrail == false);
    CHECK(head == nullptr);
    CHECK(findNodeById(head, "U1 ") == nullptr);

    err.clear();
    Candidate lead = makeValid(" U2", "Lead", 10, 1, 2, 1000, 500);
    bool insLead = insertNode(head, tail, lead, err);
    CHECK(insLead == false);
    CHECK(head == nullptr);
    CHECK(findNodeById(head, " U2") == nullptr);

    // ID sah (huruf, angka, -, _) diterima.
    err.clear();
    Candidate ok = makeValid("OK-1_a", "Aman", 10, 1, 2, 1000, 500);
    bool insOk = insertNode(head, tail, ok, err);
    CHECK(insOk == true);
    CHECK(head != nullptr);
    Node* found = findNodeById(head, "OK-1_a");
    CHECK(found != nullptr);
    if (found != nullptr) CHECK(found->data.id == "OK-1_a");

    // Setelah simpan lalu muat, ID tetap persis sama.
    const std::string path = "/tmp/umkm_id_roundtrip_tmp.csv";
    std::string saveErr;
    bool saved = saveCsv(head, path, saveErr);
    CHECK(saved == true);
    clearList(head, tail);

    LoadResult r = loadCsvTransactional(path);
    CHECK(r.ok == true);
    CHECK(r.count == 1);
    Node* n = findNodeById(r.head, "OK-1_a");
    CHECK(n != nullptr);
    if (n != nullptr) CHECK(n->data.id == "OK-1_a");
    CHECK(findNodeById(r.head, "U1 ") == nullptr);
    CHECK(findNodeById(r.head, " U2") == nullptr);

    clearList(r.head, r.tail);
    std::remove(path.c_str());
    std::cout << "[CASE] id spaces rejected + roundtrip exact done\n";
}

static void testCommaNameManualRejected() {
    Candidate c;
    c.id = "C001";
    c.namaUsaha = "Toko, Maju";
    c.jumlahPenjualan = 100; c.pertumbuhanPenjualan = 1; c.frekuensiTransaksi = 10;
    c.pendapatan = 1000000; c.totalBiaya = 800000;

    Node* head = nullptr; Node* tail = nullptr; std::string err;
    bool ins = insertNode(head, tail, c, err);
    CHECK(ins == false);
    CHECK(head == nullptr);
    CHECK(countNodes(head) == 0);
    CHECK(err.find("koma") != std::string::npos);

    // update also must reject unsafe name
    err.clear();
    Candidate base = makeValid("U001", "Aman", 10, 1, 2, 1000, 500);
    bool insBase = insertNode(head, tail, base, err);
    CHECK(insBase == true);
    err.clear();
    Candidate bad = base;
    bad.namaUsaha = "Nama\"Buruk";
    bool upd = updateNodeById(head, "U001", bad, err);
    CHECK(upd == false);
    Node* n = findNodeById(head, "U001");
    CHECK(n != nullptr);
    if (n != nullptr) CHECK(n->data.namaUsaha == "Aman");
    CHECK(err.find("koma/kutip/newline") != std::string::npos);
    clearList(head, tail);

    // manual non-finite guard still marks INVALID
    Candidate badf = base;
    badf.pendapatan = std::numeric_limits<double>::infinity();
    Candidate vb = validateAndDerive(badf);
    CHECK(vb.status == "INVALID");
    std::cout << "[CASE] comma-name rejected + non-finite guard done\n";
}

static void testSaveLoadRoundTrip() {
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    Candidate valid = makeValid("R001", "UsahaValid", 100, -2.5, 20, 1000000, 800000);
    Candidate invalid = makeValid("R002", "UsahaInvalid", 100, 1, 20, 1000000, 0); // totalBiaya 0 -> INVALID
    Candidate incomplete;
    incomplete.id = "R003";
    incomplete.namaUsaha = ""; // field wajib kosong -> DATA_INCOMPLETE
    incomplete.jumlahPenjualan = 100; incomplete.pertumbuhanPenjualan = 1; incomplete.frekuensiTransaksi = 20;
    incomplete.pendapatan = 1000000; incomplete.totalBiaya = 800000;

    CHECK(insertNode(head, tail, valid, err) == true);
    CHECK(insertNode(head, tail, invalid, err) == true);   // disimpan sebagai INVALID
    CHECK(insertNode(head, tail, incomplete, err) == true); // disimpan sebagai DATA_INCOMPLETE

    const std::string path = "/tmp/umkm_roundtrip_tmp.csv";
    std::string saveErr;
    bool saved = saveCsv(head, path, saveErr);
    CHECK(saved == true);
    clearList(head, tail);

    LoadResult r = loadCsvTransactional(path);
    CHECK(r.ok == true);
    CHECK(r.count == 3);
    Node* n1 = findNodeById(r.head, "R001");
    Node* n2 = findNodeById(r.head, "R002");
    Node* n3 = findNodeById(r.head, "R003");
    CHECK(n1 != nullptr);
    CHECK(n2 != nullptr);
    CHECK(n3 != nullptr);
    if (n1 != nullptr) {
        CHECK(n1->data.status == "VALID");
        CHECK(n1->data.namaUsaha == "UsahaValid");
        CHECK(std::abs(n1->data.keuntunganBersih - 200000.0) < 0.01);
    }
    if (n2 != nullptr) CHECK(n2->data.status == "INVALID");
    if (n3 != nullptr) CHECK(n3->data.status == "DATA_INCOMPLETE");

    clearList(r.head, r.tail);
    std::remove(path.c_str());
    std::cout << "[CASE] save/load roundtrip done\n";
}

int main() {
    testEmptyList();
    testInsertFindUpdate();
    testDeletePositions();
    testLoadValidDataset();
    testFixtureInvalidValues();
    testMalformedNoPartialLoad();
    testDuplicateIdFixture();
    testMissingFile();
    testNanInfOverflow();
    testBadIdRejected();
    testIdSpacesRejectedAndRoundTrip();
    testCommaNameManualRejected();
    testSaveLoadRoundTrip();
    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
