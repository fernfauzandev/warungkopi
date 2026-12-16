#include "m2.h"

#include <cmath>

bool m2WeightsAreValid() {
    // 0.50 + 0.30 + 0.20 harus tepat 100% (1.0); toleransi kecil untuk aritmetik desimal.
    return std::fabs(M2_TOTAL_WEIGHT - 1.0) <= 1e-12;
}

double scoreKeuntunganBersih(double x, double minVal, double maxVal) {
    return normalizeBenefit(x, minVal, maxVal);
}

double scoreEfisiensiBiaya(double x, double minVal, double maxVal) {
    return normalizeBenefit(x, minVal, maxVal);
}

double scoreMargin(double x, double minVal, double maxVal) {
    return normalizeBenefit(x, minVal, maxVal);
}

void computeM2Scores(Node* head) {
    if (!m2WeightsAreValid()) {
        return; // guard: bobot tidak valid => jangan menulis skor
    }

    bool haveValid = false;
    double minUntung = 0.0, maxUntung = 0.0;
    double minEf = 0.0, maxEf = 0.0;
    double minMargin = 0.0, maxMargin = 0.0;

    // Traversal pointer pertama: min/max HANYA dari record VALID, memakai field turunan
    // yang sudah dihitung validateAndDerive (rugi/negatif ikut dinormalisasi biasa).
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            if (!haveValid) {
                minUntung = maxUntung = c.keuntunganBersih;
                minEf = maxEf = c.efisiensiBiaya;
                minMargin = maxMargin = c.marginKeuntungan;
                haveValid = true;
            } else {
                if (c.keuntunganBersih < minUntung) minUntung = c.keuntunganBersih;
                if (c.keuntunganBersih > maxUntung) maxUntung = c.keuntunganBersih;
                if (c.efisiensiBiaya < minEf) minEf = c.efisiensiBiaya;
                if (c.efisiensiBiaya > maxEf) maxEf = c.efisiensiBiaya;
                if (c.marginKeuntungan < minMargin) minMargin = c.marginKeuntungan;
                if (c.marginKeuntungan > maxMargin) maxMargin = c.marginKeuntungan;
            }
        }
        cur = cur->next;
    }

    if (!haveValid) {
        return; // tidak ada record VALID: tidak mengubah apa pun
    }

    // Traversal kedua: isi skorM2 pada record VALID saja, presisi penuh (tanpa pembulatan).
    cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            const double sUntung = scoreKeuntunganBersih(c.keuntunganBersih, minUntung, maxUntung);
            const double sEf = scoreEfisiensiBiaya(c.efisiensiBiaya, minEf, maxEf);
            const double sMargin = scoreMargin(c.marginKeuntungan, minMargin, maxMargin);
            cur->data.skorM2 = M2_WEIGHT_KEUNTUNGAN_BERSIH * sUntung
                             + M2_WEIGHT_EFISIENSI_BIAYA * sEf
                             + M2_WEIGHT_MARGIN * sMargin;
        }
        cur = cur->next;
    }
}
