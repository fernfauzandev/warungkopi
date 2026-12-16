#ifndef M2_H
#define M2_H

#include "umkm.h"
#include "scoring.h" // normalizeBenefit bersama (tanda tangan sama dengan M1)

// Bobot indikator M2 (total harus 100% = 1.0).
constexpr double M2_WEIGHT_KEUNTUNGAN_BERSIH = 0.50;
constexpr double M2_WEIGHT_EFISIENSI_BIAYA = 0.30;
constexpr double M2_WEIGHT_MARGIN = 0.20;
constexpr double M2_TOTAL_WEIGHT =
    M2_WEIGHT_KEUNTUNGAN_BERSIH + M2_WEIGHT_EFISIENSI_BIAYA + M2_WEIGHT_MARGIN;

// Cek konsistensi bobot: total = 100% (toleransi 1e-12 untuk floating-point).
bool m2WeightsAreValid();

// Konversi skor per indikator M2 (semua BENEFIT; mudah diuji terpisah).
double scoreKeuntunganBersih(double x, double minVal, double maxVal);
double scoreEfisiensiBiaya(double x, double minVal, double maxVal);
double scoreMargin(double x, double minVal, double maxVal);

// Isi skorM2 hanya pada record VALID. Min/max diambil hanya dari record VALID.
// Field turunan (keuntunganBersih/efisiensiBiaya/marginKeuntungan) dipakai apa adanya
// dari hasil validateAndDerive (tahap 04), tidak dihitung ulang di sini.
// Record non-VALID tidak diubah; tanpa record VALID tidak mengubah apa pun.
void computeM2Scores(Node* head);

#endif
