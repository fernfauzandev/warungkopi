#ifndef SORT_SEARCH_H
#define SORT_SEARCH_H

#include "umkm.h"
#include <cstddef>
#include <string>
#include <vector>

const double RANK_EPS = 1e-9;

// Linear Search manual (tanpa std::find)
Node* linearSearchById(Node* head, const std::string& id);
Node* linearSearchByNama(Node* head, const std::string& namaUsaha);

// Selection Sort manual (tanpa std::sort)
// Mengurutkan array Candidate (record VALID) dengan tie-break:
// skorAkhir desc, jika abs(delta) <= RANK_EPS maka skorM1 desc,
// jika abs(delta) <= RANK_EPS maka id asc.
bool isBetterRanking(const Candidate& a, const Candidate& b);
void selectionSortRanking(std::vector<Candidate>& arr);

#endif
