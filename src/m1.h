#ifndef M1_H
#define M1_H

#include "umkm.h"
#include "scoring.h" // normalizeBenefit bersama (tersedia juga bagi include lama)

// Bobot indikator M1 (total harus 100% = 1.0).
constexpr double M1_WEIGHT_JUMLAH_PENJUALAN = 0.50;
constexpr double M1_WEIGHT_PERTUMBUHAN = 0.30;
constexpr double M1_WEIGHT_FREKUENSI = 0.20;
constexpr double M1_TOTAL_WEIGHT =
    M1_WEIGHT_JUMLAH_PENJUALAN + M1_WEIGHT_PERTUMBUHAN + M1_WEIGHT_FREKUENSI;

// Cek konsistensi bobot: total = 100% (toleransi 1e-12 untuk floating-point).
bool m1WeightsAreValid();

// normalizeBenefit() dideklarasikan di scoring.h (dipakai bersama M1/M2).

// Konversi skor per indikator M1 (semua BENEFIT; mudah diuji terpisah).
double scoreJumlahPenjualan(double x, double minVal, double maxVal);
double scorePertumbuhan(double x, double minVal, double maxVal);
double scoreFrekuensi(double x, double minVal, double maxVal);

// Isi skorM1 hanya pada record VALID. Min/max diambil hanya dari record VALID.
// Record non-VALID tidak diubah; tanpa record VALID tidak mengubah apa pun.
void computeM1Scores(Node* head);

#endif
