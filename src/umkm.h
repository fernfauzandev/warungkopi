#ifndef UMKM_H
#define UMKM_H

#include <string>

struct Candidate {
    std::string id;
    std::string namaUsaha;
    double jumlahPenjualan = 0.0;
    double pertumbuhanPenjualan = 0.0;
    int frekuensiTransaksi = 0;
    double pendapatan = 0.0;
    double totalBiaya = 0.0;
    double keuntunganBersih = 0.0;
    double efisiensiBiaya = 0.0;
    double marginKeuntungan = 0.0;
    std::string status = "DATA_INCOMPLETE";
    std::string catatanStatus;
    double skorM1 = 0.0;
    double skorM2 = 0.0;
    double skorAkhir = 0.0;
    std::string dataOrigin = "MANUAL";
    int seed = 0;
};

struct Node {
    Candidate data;
    Node* next = nullptr;
};

struct LoadResult {
    bool ok = false;
    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
    int errorLine = -1;
    std::string errorMessage;
};

// validation / derived
Candidate validateAndDerive(Candidate c);
bool isValidRecord(const Candidate& c);

// list operations
Node* createNode(const Candidate& c);
void appendNode(Node*& head, Node*& tail, Node* node);
bool insertNode(Node*& head, Node*& tail, const Candidate& c, std::string& error);
Node* findNodeById(Node* head, const std::string& id);
bool updateNodeById(Node* head, const std::string& id, const Candidate& newData, std::string& error);
bool deleteNodeById(Node*& head, Node*& tail, const std::string& id, std::string& error);
int countNodes(Node* head);
void displayList(Node* head);
void clearList(Node*& head, Node*& tail);

// csv
std::string candidateToCsvRow(const Candidate& c);
LoadResult loadCsvTransactional(const std::string& path);
bool saveCsv(Node* head, const std::string& path, std::string& error);

// util posisi (0-based), -1 jika tidak ditemukan
int indexOfNodeId(Node* head, const std::string& id);

#endif
