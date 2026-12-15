#include "sort_search.h"

#include <cmath>

Node* linearSearchById(Node* head, const std::string& id) {
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) {
            return cur;
        }
        cur = cur->next;
    }
    return nullptr;
}

Node* linearSearchByNama(Node* head, const std::string& namaUsaha) {
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.namaUsaha == namaUsaha) {
            return cur;
        }
        cur = cur->next;
    }
    return nullptr;
}

static bool scoreGreater(double a, double b) {
    return (a - b) > RANK_EPS;
}

static bool scoreEqual(double a, double b) {
    return std::fabs(a - b) <= RANK_EPS;
}

bool isBetterRanking(const Candidate& a, const Candidate& b) {
    if (!scoreEqual(a.skorAkhir, b.skorAkhir)) return scoreGreater(a.skorAkhir, b.skorAkhir);
    if (!scoreEqual(a.skorM1, b.skorM1)) return scoreGreater(a.skorM1, b.skorM1);
    return a.id < b.id; // asc
}

void selectionSortRanking(std::vector<Candidate>& arr) {
    const size_t n = arr.size();
    for (size_t i = 0; i + 1 < n; ++i) {
        size_t best = i;
        for (size_t j = i + 1; j < n; ++j) {
            if (isBetterRanking(arr[j], arr[best])) {
                best = j;
            }
        }
        if (best != i) {
            Candidate tmp = arr[i];
            arr[i] = arr[best];
            arr[best] = tmp;
        }
    }
}
