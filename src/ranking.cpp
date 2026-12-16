#include "ranking.h"
#include "sort_search.h"

#include <iomanip>
#include <iostream>

void computeAllScores(Node* head, std::string& note) {
    // STUB tahap 05 (sengaja): formula M1/M2/S diimplementasikan tahap 06-08.
    // Fungsi ini tidak mengubah skor; ia hanya menandai bahwa langkah compute
    // dipanggil dalam rantai call stack.
    (void)head;
    note = "computeAllScores: STUB (M1/M2/S belum dihitung; skor memakai nilai yang sudah ada)";
}

std::vector<Candidate> collectValid(Node* head) {
    std::vector<Candidate> arr;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            arr.push_back(cur->data);
        }
        cur = cur->next;
    }
    return arr;
}

std::vector<Candidate> buildRanking(Node* head, std::string& note) {
    computeAllScores(head, note); // Call Stack: showRanking -> buildRanking -> computeAllScores
    std::vector<Candidate> arr = collectValid(head);
    selectionSortRanking(arr); // Selection Sort manual + tie-break EPS
    return arr;
}

void showRanking(Node* head) {
    std::string note;
    std::vector<Candidate> ranked = buildRanking(head, note); // Call Stack: runMenu -> showRanking -> buildRanking
    std::cout << note << "\n";
    if (ranked.empty()) {
        std::cout << "Tidak ada record VALID untuk ranking.\n";
        return;
    }
    std::cout << std::left << std::setw(5) << "Rank" << std::setw(10) << "ID"
              << std::setw(16) << "Nama" << std::right << std::setw(10) << "M1"
              << std::setw(10) << "M2" << std::setw(10) << "S" << "\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < ranked.size(); ++i) {
        const Candidate& c = ranked[i];
        std::cout << std::left << std::setw(5) << (i + 1)
                  << std::setw(10) << c.id
                  << std::setw(16) << c.namaUsaha
                  << std::right << std::setw(10) << c.skorM1
                  << std::setw(10) << c.skorM2
                  << std::setw(10) << c.skorAkhir << "\n";
    }
}

void runMenu(Node* head) {
    // Demo call stack tahap 05 saja. Fungsi ini akan diganti menu interaktif asli di tahap 08.
    std::cout << "=== Demo Call Stack (tahap 05) ===\n";
    showRanking(head); // Call Stack: main -> runMenu -> showRanking
}
