#ifndef RANKING_H
#define RANKING_H

#include "umkm.h"
#include <string>
#include <vector>

// Menghitung M1, M2, dan S = 0.50*M1 + 0.50*M2 hanya untuk record VALID.
// note diisi ringkas: "Skor dihitung untuk N record VALID" atau "Tidak ada record VALID".
void computeAllScores(Node* head, std::string& note);

// Mengumpulkan record VALID ke array (copy) untuk diurutkan.
std::vector<Candidate> collectValid(Node* head);

// buildRanking: memanggil computeAllScores lalu membangun daftar ranking VALID terurut.
std::vector<Candidate> buildRanking(Node* head, std::string& note);

// showRanking: memanggil buildRanking, menampilkan ranking VALID dan daftar non-VALID.
void showRanking(Node* head);

#endif
