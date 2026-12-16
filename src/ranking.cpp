#include "ranking.h"
#include "m1.h"
#include "m2.h"
#include "sort_search.h"

#include <iomanip>
#include <iostream>

void computeAllScores(Node* head, std::string& note) {
    // Call Stack: buildRanking -> computeAllScores -> computeM1Scores/computeM2Scores.
    computeM1Scores(head);
    computeM2Scores(head);

    int validCount = 0;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            // Presisi internal penuh; pembulatan 2 desimal hanya saat tampil.
            cur->data.skorAkhir = 0.50 * cur->data.skorM1 + 0.50 * cur->data.skorM2;
            ++validCount;
        }
        cur = cur->next;
    }

    if (validCount == 0) {
        note = "Tidak ada record VALID";
    } else {
        note = "Skor dihitung untuk " + std::to_string(validCount) + " record VALID";
    }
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
    std::vector<Candidate> ranked = buildRanking(head, note); // runMenu -> showRanking -> buildRanking
    std::cout << note << "\n";
    if (head == nullptr) {
        std::cout << "Data kosong.\n";
        return;
    }
    if (ranked.empty()) {
        std::cout << "Tidak ada record VALID untuk ranking.\n";
    } else {
        std::cout << std::left << std::setw(5) << "Rank" << std::setw(10) << "ID"
                  << std::setw(16) << "Nama" << std::right << std::setw(10) << "M1"
                  << std::setw(10) << "M2" << std::setw(10) << "S"
                  << std::setw(20) << "Status" << "\n";
        std::cout << std::fixed << std::setprecision(2);
        for (size_t i = 0; i < ranked.size(); ++i) {
            const Candidate& c = ranked[i];
            std::cout << std::left << std::setw(5) << (i + 1)
                      << std::setw(10) << c.id
                      << std::setw(16) << c.namaUsaha
                      << std::right << std::setw(10) << c.skorM1
                      << std::setw(10) << c.skorM2
                      << std::setw(10) << c.skorAkhir
                      << std::setw(20) << c.status << "\n";
        }
    }

    // Record non-VALID tetap ditampilkan terpisah beserta alasannya.
    bool anyNonValid = false;
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        if (c.status != "VALID") {
            if (!anyNonValid) {
                std::cout << "\nRecord berikut tidak masuk ranking:\n";
                std::cout << std::left << std::setw(10) << "ID" << std::setw(16) << "Nama"
                          << std::setw(18) << "Status" << "Alasan\n";
                anyNonValid = true;
            }
            std::cout << std::left << std::setw(10) << c.id
                      << std::setw(16) << c.namaUsaha
                      << std::setw(18) << c.status
                      << (c.catatanStatus.empty() ? "-" : c.catatanStatus) << "\n";
        }
        cur = cur->next;
    }
}
