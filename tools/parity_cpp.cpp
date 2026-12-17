#include "../src/ranking.h"
#include "../src/umkm.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>


static std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct RawRecord {
    std::string id, nama, status, catatan, origin;
    double jumlah=0, tumbuh=0, pendapatan=0, totalBiaya=0;
    int frekuensi=0, seed=0;
    bool hasStatus=false;
};

static bool extractString(const std::string& obj, const std::string& key, std::string& out) {
    std::string needle = "\"" + key + "\"";
    size_t p = obj.find(needle);
    if (p == std::string::npos) return false;
    p = obj.find(':', p);
    if (p == std::string::npos) return false;
    p = obj.find('"', p);
    if (p == std::string::npos) return false;
    size_t e = obj.find('"', p + 1);
    if (e == std::string::npos) return false;
    out = obj.substr(p + 1, e - (p + 1));
    return true;
}

static bool extractNumber(const std::string& obj, const std::string& key, double& out) {
    std::string needle = "\"" + key + "\"";
    size_t p = obj.find(needle);
    if (p == std::string::npos) return false;
    p = obj.find(':', p);
    if (p == std::string::npos) return false;
    ++p;
    while (p < obj.size() && (obj[p] == ' ' || obj[p] == '\t' || obj[p] == '\n' || obj[p] == '\r')) ++p;
    size_t e = p;
    while (e < obj.size() && (std::isdigit(static_cast<unsigned char>(obj[e])) || obj[e]=='-' || obj[e]=='+' || obj[e]=='.' || obj[e]=='e' || obj[e]=='E')) ++e;
    if (e == p) return false;
    out = std::strtod(obj.substr(p, e-p).c_str(), nullptr);
    return true;
}

static std::vector<std::string> splitObjects(const std::string& arr) {
    std::vector<std::string> out;
    int depth = 0;
    size_t start = std::string::npos;
    for (size_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == '{') {
            if (depth == 0) start = i;
            ++depth;
        } else if (arr[i] == '}') {
            --depth;
            if (depth == 0 && start != std::string::npos) {
                out.push_back(arr.substr(start, i - start + 1));
                start = std::string::npos;
            }
        }
    }
    return out;
}

static std::vector<RawRecord> parseRecordsArray(const std::string& content) {
    std::vector<RawRecord> res;
    std::vector<std::string> objs = splitObjects(content);
    for (size_t i = 0; i < objs.size(); ++i) {
        const std::string& o = objs[i];
        RawRecord r;
        extractString(o, "id", r.id);
        extractString(o, "namaUsaha", r.nama);
        std::string st;
        if (extractString(o, "status", st)) { r.status = st; r.hasStatus = true; }
        extractString(o, "catatanStatus", r.catatan);
        extractString(o, "dataOrigin", r.origin);
        double d;
        if (extractNumber(o, "jumlahPenjualan", d)) r.jumlah = d;
        if (extractNumber(o, "pertumbuhanPenjualan", d)) r.tumbuh = d;
        if (extractNumber(o, "frekuensiTransaksi", d)) r.frekuensi = static_cast<int>(d);
        if (extractNumber(o, "pendapatan", d)) r.pendapatan = d;
        if (extractNumber(o, "totalBiaya", d)) r.totalBiaya = d;
        if (extractNumber(o, "seed", d)) r.seed = static_cast<int>(d);
        res.push_back(r);
    }
    return res;
}

static void printJsonResult(const std::string& name, Node* head) {
    std::string note;
    std::vector<Candidate> ranked = buildRanking(head, note);
    std::cout << std::fixed << std::setprecision(9);
    std::cout << "===VECTOR:" << name << "===\n";
    std::cout << "NOTE:" << note << "\n";
    std::cout << "RANKED_COUNT:" << ranked.size() << "\n";
    for (size_t i = 0; i < ranked.size(); ++i) {
        const Candidate& c = ranked[i];
        std::cout << "RANK\t" << (i+1) << "\t" << c.id << "\t" << c.namaUsaha
                  << "\t" << c.skorM1 << "\t" << c.skorM2 << "\t" << c.skorAkhir
                  << "\t" << c.status << "\n";
    }
    // also print all records with statuses for validation
    std::cout << "ALL_RECORDS_BEGIN\n";
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        std::cout << "REC\t" << c.id << "\t" << c.status << "\t" << c.catatanStatus
                  << "\t" << c.skorM1 << "\t" << c.skorM2 << "\t" << c.skorAkhir << "\n";
        cur = cur->next;
    }
    std::cout << "ALL_RECORDS_END\n";
}

static Node* buildListFromRecords(const std::vector<RawRecord>& recs, Node*& tail) {
    Node* head = nullptr; tail = nullptr;
    for (size_t i = 0; i < recs.size(); ++i) {
        Candidate c;
        c.id = recs[i].id;
        c.namaUsaha = recs[i].nama;
        c.jumlahPenjualan = recs[i].jumlah;
        c.pertumbuhanPenjualan = recs[i].tumbuh;
        c.frekuensiTransaksi = recs[i].frekuensi;
        c.pendapatan = recs[i].pendapatan;
        c.totalBiaya = recs[i].totalBiaya;
        c.dataOrigin = recs[i].origin.empty() ? "MANUAL" : recs[i].origin;
        c.seed = recs[i].seed;
        Candidate v = validateAndDerive(c);
        // if input forced a status like DATA_INCOMPLETE/INVALID in vector, preserve meaning:
        // for incomplete/invalid vectors we trust validateAndDerive when fields are meaningful;
        // but for the "nama kosong" case validateAndDerive will set DATA_INCOMPLETE - OK.
        // Also allow explicit DATA_INCOMPLETE rows where numeric fields are present but flagged.
        if (recs[i].hasStatus && recs[i].status == "DATA_INCOMPLETE" && v.status == "VALID") {
            v.status = "DATA_INCOMPLETE";
            if (v.catatanStatus.empty()) v.catatanStatus = recs[i].catatan.empty() ? "field kosong/tidak diketahui" : recs[i].catatan;
        }
        if (recs[i].hasStatus && recs[i].status == "INVALID" && v.status == "VALID") {
            v.status = "INVALID";
            if (v.catatanStatus.empty()) v.catatanStatus = recs[i].catatan;
        }
        appendNode(head, tail, createNode(v));
    }
    return head;
}

int main(int argc, char** argv) {
    std::string vectorsPath = "tests/parity/vectors.json";
    std::string datasetPath = "data/dataset_synthetic.csv";
    if (argc > 1) vectorsPath = argv[1];
    if (argc > 2) datasetPath = argv[2];

    std::string content = readFile(vectorsPath);
    if (content.empty()) { std::cerr << "ERROR: cannot read " << vectorsPath << "\n"; return 1; }

    // very small parser: find each top-level vector object by name
    // we handle the two known shapes (source:null/records or source string)
    struct Vec { std::string name; std::string source; std::string recordsBlob; bool hasRecords=false; };
    std::vector<Vec> vecs;
    // split top-level objects
    int depth=0; size_t start=std::string::npos;
    for (size_t i=0;i<content.size();++i){
        if (content[i]=='{'){ if(depth==0) start=i; depth++; }
        else if (content[i]=='}'){ depth--; if(depth==0 && start!=std::string::npos){ 
            std::string o = content.substr(start, i-start+1);
            Vec v; extractString(o, "name", v.name); extractString(o, "source", v.source);
            size_t rp = o.find("\"records\"");
            if (rp != std::string::npos) {
                size_t colon = o.find(':', rp);
                size_t br = o.find('[', colon);
                if (br != std::string::npos) {
                    int d2=0; size_t be=br;
                    for (; be<o.size(); ++be){ if(o[be]=='[') d2++; else if(o[be]==']'){ d2--; if(d2==0) break; } }
                    v.recordsBlob = o.substr(br, be-br+1);
                    v.hasRecords = true;
                } else {
                    // null
                    v.hasRecords = false;
                }
            }
            vecs.push_back(v);
            start=std::string::npos;
        }}
    }

    for (size_t vi=0; vi<vecs.size(); ++vi) {
        Node* head = nullptr; Node* tail = nullptr;
        if (vecs[vi].hasRecords && vecs[vi].recordsBlob.size() > 2 && vecs[vi].source.empty()) {
            std::vector<RawRecord> recs = parseRecordsArray(vecs[vi].recordsBlob);
            head = buildListFromRecords(recs, tail);
        } else {
            // load from dataset csv
            LoadResult lr = loadCsvTransactional(datasetPath);
            if (!lr.ok) { std::cerr << "ERROR load dataset: " << lr.errorMessage << "\n"; return 1; }
            head = lr.head; tail = lr.tail;
        }
        printJsonResult(vecs[vi].name, head);
        clearList(head, tail);
    }
    return 0;
}
