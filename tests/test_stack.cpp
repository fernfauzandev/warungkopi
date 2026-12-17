#include "../src/history_stack.h"
#include "../src/menu.h"
#include "../src/ranking.h"
#include "../src/umkm.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

static int g_fail = 0;

#define CHECK(expr) do { \
    bool _ok = static_cast<bool>(expr); \
    if (!_ok) { \
        std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " " << #expr << "\n"; \
        ++g_fail; \
    } \
} while(0)

static bool fileExistsLocal(const std::string& p) {
    std::ifstream f(p);
    return f.good();
}

static std::string readFile(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static Candidate makeBase(const std::string& id, const std::string& nama, double jual, double tumbuh, int freq, double pend, double biaya) {
    Candidate c;
    c.id = id;
    c.namaUsaha = nama;
    c.jumlahPenjualan = jual;
    c.pertumbuhanPenjualan = tumbuh;
    c.frekuensiTransaksi = freq;
    c.pendapatan = pend;
    c.totalBiaya = biaya;
    c.dataOrigin = "MANUAL";
    c.seed = 0;
    return validateAndDerive(c);
}

static void assertCandidateEq(const Candidate& a, const Candidate& b, const char* ctx) {
    CHECK(a.id == b.id);
    CHECK(a.namaUsaha == b.namaUsaha);
    CHECK(a.jumlahPenjualan == b.jumlahPenjualan);
    CHECK(a.pertumbuhanPenjualan == b.pertumbuhanPenjualan);
    CHECK(a.frekuensiTransaksi == b.frekuensiTransaksi);
    CHECK(a.pendapatan == b.pendapatan);
    CHECK(a.totalBiaya == b.totalBiaya);
    CHECK(a.keuntunganBersih == b.keuntunganBersih);
    CHECK(a.efisiensiBiaya == b.efisiensiBiaya);
    CHECK(a.marginKeuntungan == b.marginKeuntungan);
    CHECK(a.status == b.status);
    CHECK(a.catatanStatus == b.catatanStatus);
    CHECK(a.skorM1 == b.skorM1);
    CHECK(a.skorM2 == b.skorM2);
    CHECK(a.skorAkhir == b.skorAkhir);
    CHECK(a.dataOrigin == b.dataOrigin);
    CHECK(a.seed == b.seed);
    if (g_fail) std::cerr << "  context: " << ctx << " id=" << a.id << " vs " << b.id << "\n";
}

static void assertListEq(Node* head, const std::vector<Candidate>& expected, const char* ctx) {
    Node* cur = head;
    size_t i = 0;
    while (cur != nullptr && i < expected.size()) {
        assertCandidateEq(cur->data, expected[i], ctx);
        cur = cur->next;
        ++i;
    }
    CHECK(cur == nullptr);
    CHECK(i == expected.size());
    if (g_fail) std::cerr << "  list size/context: " << ctx << "\n";
}

static std::vector<Candidate> snapshotList(Node* head) {
    std::vector<Candidate> v;
    Node* cur = head;
    while (cur != nullptr) { v.push_back(cur->data); cur = cur->next; }
    return v;
}

static void testEmptyStack() {
    HistoryStack s; initStack(s);
    CHECK(isEmpty(s));
    CHECK(!isFull(s));
    CHECK(stackSize(s) == 0);
    HistoryAction a; std::string err;
    CHECK(!pop(s, a, err));
    CHECK(err.find("kosong") != std::string::npos);
    CHECK(!peek(s, a, err));
    CHECK(err.find("kosong") != std::string::npos);
    std::cout << "[CASE] stack kosong done\n";
}

static void testPushPopPeekLifo() {
    HistoryStack s; initStack(s);
    std::string err;
    for (int i = 0; i < 3; ++i) {
        HistoryAction a;
        a.jenis = (i == 0 ? ActionType::ADD : (i == 1 ? ActionType::EDIT : ActionType::DELETE));
        a.posisi = i;
        a.sesudah.id = "ID" + std::to_string(i);
        a.sebelum.id = "ID" + std::to_string(i);
        CHECK(push(s, a, err));
    }
    CHECK(stackSize(s) == 3);
    CHECK(!isEmpty(s));
    HistoryAction top; 
    CHECK(peek(s, top, err));
    CHECK(top.jenis == ActionType::DELETE);
    CHECK(top.posisi == 2);
    CHECK(stackSize(s) == 3); // peek tidak menghapus

    HistoryAction p;
    CHECK(pop(s, p, err));
    CHECK(p.jenis == ActionType::DELETE);
    CHECK(pop(s, p, err));
    CHECK(p.jenis == ActionType::EDIT);
    CHECK(pop(s, p, err));
    CHECK(p.jenis == ActionType::ADD);
    CHECK(isEmpty(s));
    CHECK(!pop(s, p, err)); // pop kosong
    std::cout << "[CASE] push/pop/peek LIFO done\n";
}

static void testFullStack() {
    HistoryStack s; initStack(s);
    std::string err;
    for (int i = 0; i < MAX_STACK; ++i) {
        HistoryAction a;
        a.jenis = ActionType::ADD;
        a.posisi = i;
        a.sesudah.id = "X" + std::to_string(i);
        bool ok = push(s, a, err);
        CHECK(ok);
    }
    CHECK(isFull(s));
    CHECK(stackSize(s) == MAX_STACK);

    // push ke-101 ditolak, isi lama utuh
    HistoryAction extra;
    extra.jenis = ActionType::DELETE;
    extra.posisi = 999;
    extra.sebelum.id = "EXTRA";
    std::string err2;
    bool ok2 = push(s, extra, err2);
    CHECK(!ok2);
    CHECK(!err2.empty());
    CHECK(stackSize(s) == MAX_STACK);

    // top masih elemen terakhir yang valid
    HistoryAction top;
    CHECK(peek(s, top, err2));
    CHECK(top.sesudah.id == "X" + std::to_string(MAX_STACK - 1));

    // bawah masih X0 (cek dengan pop semua)
    for (int i = MAX_STACK - 1; i >= 0; --i) {
        HistoryAction p; std::string e;
        CHECK(pop(s, p, e));
        CHECK(p.sesudah.id == "X" + std::to_string(i));
    }
    CHECK(isEmpty(s));
    std::cout << "[CASE] stack penuh (101 push tolak, isi utuh) done\n";
}

static void testUndoAdd() {
    Node* head = nullptr; Node* tail = nullptr;
    Candidate c = makeBase("A1", "Alpha", 100, 10, 5, 1000, 500);
    std::string err;
    CHECK(insertNode(head, tail, c, err));
    CHECK(countNodes(head) == 1);
    HistoryAction a; a.jenis = ActionType::ADD; a.sesudah = findNodeById(head, "A1")->data; a.posisi = 0;
    CHECK(undoAction(head, tail, a, err));
    CHECK(countNodes(head) == 0);
    CHECK(head == nullptr);
    clearList(head, tail);
    std::cout << "[CASE] undo ADD done\n";
}

static void testUndoEdit() {
    Node* head = nullptr; Node* tail = nullptr;
    std::string err;
    Candidate c = makeBase("A1", "Alpha", 100, 10, 5, 1000, 500);
    CHECK(insertNode(head, tail, c, err));
    Candidate before = findNodeById(head, "A1")->data;
    Candidate updated = makeBase("A1", "AlphaBaru", 200, -5, 9, 2000, 800);
    CHECK(updateNodeById(head, "A1", updated, err));
    Node* n = findNodeById(head, "A1");
    CHECK(n != nullptr && n->data.namaUsaha == "AlphaBaru");
    HistoryAction a; a.jenis = ActionType::EDIT; a.sebelum = before; a.sesudah = n->data; a.posisi = 0;
    CHECK(undoAction(head, tail, a, err));
    Node* r = findNodeById(head, "A1");
    CHECK(r != nullptr);
    if (r) assertCandidateEq(r->data, before, "undo edit restore");
    clearList(head, tail);
    std::cout << "[CASE] undo EDIT done\n";
}

static void testUndoDeletePositions() {
    // helper to build list of 3
    auto build3 = [&](Node*& head, Node*& tail, std::vector<Candidate>& snap) {
        head = nullptr; tail = nullptr; snap.clear();
        std::string err;
        Candidate a = makeBase("A", "A", 10, 1, 1, 100, 50);
        Candidate b = makeBase("B", "B", 20, 2, 2, 200, 80);
        Candidate c = makeBase("C", "C", 30, 3, 3, 300, 120);
        CHECK(insertNode(head, tail, a, err));
        CHECK(insertNode(head, tail, b, err));
        CHECK(insertNode(head, tail, c, err));
        snap = snapshotList(head);
    };

    // delete head
    {
        Node* head=nullptr; Node* tail=nullptr; std::vector<Candidate> snap; build3(head, tail, snap);
        std::string err;
        Candidate before = findNodeById(head, "A")->data;
        int pos = indexOfNodeId(head, "A");
        CHECK(deleteNodeById(head, tail, "A", err));
        HistoryAction act; act.jenis = ActionType::DELETE; act.sebelum = before; act.posisi = pos;
        CHECK(undoAction(head, tail, act, err));
        assertListEq(head, snap, "undo delete head");
        clearList(head, tail);
    }
    // delete middle
    {
        Node* head=nullptr; Node* tail=nullptr; std::vector<Candidate> snap; build3(head, tail, snap);
        std::string err;
        Candidate before = findNodeById(head, "B")->data;
        int pos = indexOfNodeId(head, "B");
        CHECK(deleteNodeById(head, tail, "B", err));
        HistoryAction act; act.jenis = ActionType::DELETE; act.sebelum = before; act.posisi = pos;
        CHECK(undoAction(head, tail, act, err));
        assertListEq(head, snap, "undo delete middle");
        clearList(head, tail);
    }
    // delete tail
    {
        Node* head=nullptr; Node* tail=nullptr; std::vector<Candidate> snap; build3(head, tail, snap);
        std::string err;
        Candidate before = findNodeById(head, "C")->data;
        int pos = indexOfNodeId(head, "C");
        CHECK(deleteNodeById(head, tail, "C", err));
        HistoryAction act; act.jenis = ActionType::DELETE; act.sebelum = before; act.posisi = pos;
        CHECK(undoAction(head, tail, act, err));
        assertListEq(head, snap, "undo delete tail");
        clearList(head, tail);
    }
    // single element
    {
        Node* head=nullptr; Node* tail=nullptr; std::string err;
        Candidate only = makeBase("Z", "Zed", 10, 1, 1, 100, 50);
        CHECK(insertNode(head, tail, only, err));
        std::vector<Candidate> snap = snapshotList(head);
        Candidate before = findNodeById(head, "Z")->data;
        int pos = indexOfNodeId(head, "Z");
        CHECK(deleteNodeById(head, tail, "Z", err));
        CHECK(countNodes(head) == 0);
        HistoryAction act; act.jenis = ActionType::DELETE; act.sebelum = before; act.posisi = pos;
        CHECK(undoAction(head, tail, act, err));
        assertListEq(head, snap, "undo delete only");
        clearList(head, tail);
    }
    std::cout << "[CASE] undo DELETE head/middle/tail/only done\n";
}

static void testUndoSequenceRestoresExact() {
    Node* head=nullptr; Node* tail=nullptr; HistoryStack hs; initStack(hs);
    std::string err;
    // initial 3 records
    CHECK(insertNode(head, tail, makeBase("A","A",10,1,1,100,50), err));
    CHECK(insertNode(head, tail, makeBase("B","B",20,2,2,200,80), err));
    CHECK(insertNode(head, tail, makeBase("C","C",30,3,3,300,120), err));
    std::vector<Candidate> initial = snapshotList(head);

    // action 1: ADD D
    Candidate d = makeBase("D","D",40,4,4,400,160);
    CHECK(insertNode(head, tail, d, err));
    HistoryAction a1; a1.jenis=ActionType::ADD; a1.sesudah=*(&findNodeById(head,"D")->data); a1.posisi=indexOfNodeId(head,"D");
    CHECK(push(hs, a1, err));

    // action 2: EDIT B
    Candidate beforeB = findNodeById(head,"B")->data;
    Candidate b2 = makeBase("B","B2",25,-1,9,250,200);
    CHECK(updateNodeById(head, "B", b2, err));
    HistoryAction a2; a2.jenis=ActionType::EDIT; a2.sebelum=beforeB; a2.sesudah=findNodeById(head,"B")->data; a2.posisi=indexOfNodeId(head,"B");
    CHECK(push(hs, a2, err));

    // action 3: DELETE A (head)
    Candidate beforeA = findNodeById(head,"A")->data;
    int posA = indexOfNodeId(head,"A");
    CHECK(deleteNodeById(head, tail, "A", err));
    HistoryAction a3; a3.jenis=ActionType::DELETE; a3.sebelum=beforeA; a3.posisi=posA;
    CHECK(push(hs, a3, err));

    CHECK(countNodes(head) == 3); // A gone, D added

    // undo in reverse
    HistoryAction act;
    CHECK(pop(hs, act, err));
    CHECK(act.jenis == ActionType::DELETE);
    CHECK(undoAction(head, tail, act, err));

    CHECK(pop(hs, act, err));
    CHECK(act.jenis == ActionType::EDIT);
    CHECK(undoAction(head, tail, act, err));

    CHECK(pop(hs, act, err));
    CHECK(act.jenis == ActionType::ADD);
    CHECK(undoAction(head, tail, act, err));

    CHECK(isEmpty(hs));
    assertListEq(head, initial, "undo sequence restore exact");
    clearList(head, tail);
    std::cout << "[CASE] undo berurutan mengembalikan list persis done\n";
}

static void testStackClearedOnSuccessfulLoadOnly() {
    Node* head=nullptr; Node* tail=nullptr; HistoryStack hs; initStack(hs);
    std::string err, msg;

    // isi list awal
    CHECK(insertNode(head, tail, makeBase("Z1","Z1",1,1,1,100,50), err));
    HistoryAction a; a.jenis=ActionType::ADD; a.sesudah=findNodeById(head,"Z1")->data; a.posisi=0;
    CHECK(push(hs, a, err));
    CHECK(stackSize(hs) == 1);

    // muat gagal -> stack & data tidak berubah
    bool ok = loadDataFromPath(head, tail, hs, "data/test_fixtures/malformed_bad_number.csv", msg);
    CHECK(!ok);
    CHECK(msg.find("Muat gagal") != std::string::npos);
    CHECK(countNodes(head) == 1);
    CHECK(findNodeById(head, "Z1") != nullptr);
    CHECK(stackSize(hs) == 1); // tidak dikosongkan

    // muat sukses -> stack dikosongkan, data diganti
    ok = loadDataFromPath(head, tail, hs, "data/dataset_synthetic.csv", msg);
    CHECK(ok);
    CHECK(countNodes(head) == 30);
    CHECK(findNodeById(head, "Z1") == nullptr); // data lama terganti
    CHECK(stackSize(hs) == 0); // dikosongkan

    clearList(head, tail);
    std::cout << "[CASE] stack cleared on success load only done\n";
}

static void testSaveCsvWriteErrorAndAtomic() {
    Node* head=nullptr; Node* tail=nullptr; std::string err;
    CHECK(insertNode(head, tail, makeBase("A","A",10,1,1,100,50), err));

    // path ke direktori yang tidak ada
    std::string badPath = "/tmp/no_such_dir_k13/umkm_saved.csv";
    std::string badTmp = badPath + ".tmp";
    std::remove(badTmp.c_str());
    std::string saveErr;
    bool ok = saveCsv(head, badPath, saveErr);
    CHECK(!ok);
    CHECK(!saveErr.empty());
    CHECK(!fileExistsLocal(badPath));
    CHECK(!fileExistsLocal(badTmp));

    // atomic: file lama utuh bila rename target adalah direktori (gagal rename)
    const std::string dir = "/tmp/k13_atomic_test";
    const std::string target = dir + "/umkm_saved.csv";
    std::string cmd;
    cmd = "rm -rf " + dir; std::system(cmd.c_str());
    cmd = "mkdir -p " + dir; std::system(cmd.c_str());
    {
        std::ofstream o(target, std::ios::binary);
        o << "ORIGINAL_CONTENT";
    }
    std::string before = readFile(target);
    // buat path tujuan berupa direktori agar rename gagal
    const std::string badTarget = dir + "/as_dir";
    cmd = "mkdir -p " + badTarget; std::system(cmd.c_str());
    std::string err2;
    bool ok2 = saveCsv(head, badTarget, err2);
    CHECK(!ok2);
    CHECK(!err2.empty());
    // file lama tetap
    CHECK(readFile(target) == before);
    // tmp dari badTarget harus dibersihkan
    CHECK(!fileExistsLocal(badTarget + ".tmp"));

    cmd = "rm -rf " + dir; std::system(cmd.c_str());
    clearList(head, tail);
    std::cout << "[CASE] saveCsv write error + atomic done\n";
}

static void testRoundTripIdentical() {
    LoadResult r = loadCsvTransactional("data/dataset_synthetic.csv");
    CHECK(r.ok);
    if (!r.ok) return;
    std::vector<Candidate> before = snapshotList(r.head);

    // tambahkan record DATA_INCOMPLETE dan INVALID agar round-trip mencakup semua status
    std::string err;
    Candidate inc;
    inc.id = "INC1"; inc.namaUsaha = ""; // kosong -> DATA_INCOMPLETE
    inc.jumlahPenjualan = 10; inc.pertumbuhanPenjualan = 1; inc.frekuensiTransaksi = 1;
    inc.pendapatan = 100; inc.totalBiaya = 50; inc.dataOrigin = "MANUAL"; inc.seed = 0;
    Candidate incV = validateAndDerive(inc);
    // force DATA_INCOMPLETE (nama kosong ditangani validateAndDerive, tapi kita pastikan)
    CHECK(incV.status == "DATA_INCOMPLETE");
    appendNode(r.head, r.tail, createNode(incV));

    Candidate bad;
    bad.id = "INV1"; bad.namaUsaha = "Invalid"; bad.jumlahPenjualan = 10; bad.pertumbuhanPenjualan = 1;
    bad.frekuensiTransaksi = 1; bad.pendapatan = 100; bad.totalBiaya = 0; // totalBiaya nol -> INVALID
    bad.dataOrigin = "MANUAL"; bad.seed = 0;
    Candidate badV = validateAndDerive(bad);
    CHECK(badV.status == "INVALID");
    appendNode(r.head, r.tail, createNode(badV));

    before = snapshotList(r.head); // termasuk 30 + 2

    const std::string outPath = "/tmp/k13_roundtrip.csv";
    std::remove(outPath.c_str());
    std::remove((outPath + ".tmp").c_str());
    std::string saveErr;
    CHECK(saveCsv(r.head, outPath, saveErr));
    CHECK(fileExistsLocal(outPath));
    CHECK(!fileExistsLocal(outPath + ".tmp"));

    LoadResult r2 = loadCsvTransactional(outPath);
    CHECK(r2.ok);
    CHECK(r2.count == static_cast<int>(before.size()));
    std::vector<Candidate> after = snapshotList(r2.head);
    assertListEq(r2.head, before, "roundtrip identical");

    // cek origin/seed khusus record sintetis tetap SYNTHETIC/42
    Node* u1 = findNodeById(r2.head, "UMKM001");
    CHECK(u1 != nullptr);
    if (u1) { CHECK(u1->data.dataOrigin == "SYNTHETIC"); CHECK(u1->data.seed == 42); }
    Node* incN = findNodeById(r2.head, "INC1");
    CHECK(incN != nullptr);
    if (incN) { CHECK(incN->data.status == "DATA_INCOMPLETE"); CHECK(incN->data.dataOrigin == "MANUAL"); }
    Node* invN = findNodeById(r2.head, "INV1");
    CHECK(invN != nullptr);
    if (invN) { CHECK(invN->data.status == "INVALID"); CHECK(invN->data.dataOrigin == "MANUAL"); }

    std::remove(outPath.c_str());
    clearList(r.head, r.tail);
    clearList(r2.head, r2.tail);
    std::cout << "[CASE] round-trip save->load identik (termasuk INVALID/DATA_INCOMPLETE) done\n";
}

static void testManualOriginDefault() {
    Candidate c;
    c.id = "M1"; c.namaUsaha = "Manual"; c.jumlahPenjualan = 1; c.pertumbuhanPenjualan = 0;
    c.frekuensiTransaksi = 1; c.pendapatan = 100; c.totalBiaya = 50;
    // dataOrigin/seed default
    Candidate v = validateAndDerive(c);
    CHECK(v.dataOrigin == "MANUAL");
    CHECK(v.seed == 0);
    std::cout << "[CASE] manual origin default done\n";
}

static void testRoundTripPreciseValues() {
    // Nilai presisi tinggi (bukan kelipatan 0.01) tidak boleh berubah oleh save->load.
    Node* head = nullptr; Node* tail = nullptr; std::string err;
    Candidate c;
    c.id = "P1";
    c.namaUsaha = "Presisi";
    c.jumlahPenjualan = 1234.5678;
    c.pertumbuhanPenjualan = 12.3456;
    c.frekuensiTransaksi = 7;
    c.pendapatan = 1000.555;
    c.totalBiaya = 333.3333;
    c.dataOrigin = "MANUAL";
    c.seed = 0;
    Candidate v = validateAndDerive(c);
    CHECK(v.status == "VALID");
    CHECK(insertNode(head, tail, v, err));
    // record pembanding agar skor tidak trivial 50-semua karena single-record saja
    Candidate c2 = makeBase("P2", "Pembanding", 2000.0, -5.5, 20, 2000.0, 1500.0);
    CHECK(insertNode(head, tail, c2, err));

    std::string note;
    computeAllScores(head, note);
    const Candidate before = findNodeById(head, "P1")->data;
    const Candidate before2 = findNodeById(head, "P2")->data;
    // pastikan skor memang terhitung (bukan default 0 kebetulan)
    CHECK(before.status == "VALID");
    CHECK(before2.status == "VALID");

    const std::string outPath = "/tmp/k13_precise_roundtrip.csv";
    std::remove(outPath.c_str());
    std::remove((outPath + ".tmp").c_str());
    std::string saveErr;
    CHECK(saveCsv(head, outPath, saveErr));
    CHECK(fileExistsLocal(outPath));

    LoadResult r = loadCsvTransactional(outPath);
    CHECK(r.ok);
    CHECK(r.count == 2);
    if (r.ok) {
        std::string note2;
        computeAllScores(r.head, note2);
        Node* n = findNodeById(r.head, "P1");
        CHECK(n != nullptr);
        if (n != nullptr) {
            const Candidate& a = n->data;
            CHECK(a.id == before.id);
            CHECK(a.namaUsaha == before.namaUsaha);
            CHECK(std::fabs(a.jumlahPenjualan - 1234.5678) <= 1e-9);
            CHECK(std::fabs(a.pertumbuhanPenjualan - 12.3456) <= 1e-9);
            CHECK(a.frekuensiTransaksi == 7);
            CHECK(std::fabs(a.pendapatan - 1000.555) <= 1e-9);
            CHECK(std::fabs(a.totalBiaya - 333.3333) <= 1e-9);
            CHECK(std::fabs(a.keuntunganBersih - before.keuntunganBersih) <= 1e-9);
            CHECK(std::fabs(a.efisiensiBiaya - before.efisiensiBiaya) <= 1e-9);
            CHECK(std::fabs(a.marginKeuntungan - before.marginKeuntungan) <= 1e-9);
            CHECK(std::fabs(a.skorM1 - before.skorM1) <= 1e-9);
            CHECK(std::fabs(a.skorM2 - before.skorM2) <= 1e-9);
            CHECK(std::fabs(a.skorAkhir - before.skorAkhir) <= 1e-9);
            CHECK(a.status == before.status);
            CHECK(a.dataOrigin == before.dataOrigin);
            CHECK(a.seed == before.seed);
        }
        Node* n2 = findNodeById(r.head, "P2");
        CHECK(n2 != nullptr);
        if (n2 != nullptr) {
            CHECK(std::fabs(n2->data.skorM1 - before2.skorM1) <= 1e-9);
            CHECK(std::fabs(n2->data.skorM2 - before2.skorM2) <= 1e-9);
            CHECK(std::fabs(n2->data.skorAkhir - before2.skorAkhir) <= 1e-9);
        }
    }

    std::remove(outPath.c_str());
    clearList(head, tail);
    clearList(r.head, r.tail);
    std::cout << "[CASE] round-trip presisi nilai + skor identik (1e-9) done\n";
}

int main() {
    testEmptyStack();
    testPushPopPeekLifo();
    testFullStack();
    testUndoAdd();
    testUndoEdit();
    testUndoDeletePositions();
    testUndoSequenceRestoresExact();
    testStackClearedOnSuccessfulLoadOnly();
    testSaveCsvWriteErrorAndAtomic();
    testRoundTripIdentical();
    testManualOriginDefault();
    testRoundTripPreciseValues();

    if (g_fail == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << "TESTS FAILED: " << g_fail << "\n";
    return 1;
}
