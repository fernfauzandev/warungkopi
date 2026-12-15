#ifndef RANKING_H
#define RANKING_H

#include "umkm.h"
#include <string>
#include <vector>

// STUB tahap 05: perhitungan M1/M2/S belum diimplementasikan (tahap 06-08).
// Fungsi ini sengaja tidak mengubah skor agar tes dapat mengisi skor manual.
void computeAllScores(Node* head, std::string& note);

// Mengumpulkan record VALID ke array (copy) untuk diurutkan.
std::vector<Candidate> collectValid(Node* head);

// buildRanking: memanggil computeAllScores lalu membangun daftar ranking VALID terurut.
std::vector<Candidate> buildRanking(Node* head, std::string& note);

// showRanking: memanggil buildRanking lalu menampilkan hasil.
void showRanking(Node* head);

// Menu sederhana untuk demonstrasi Call Stack nyata.
void runMenu(Node* head);

#endif
