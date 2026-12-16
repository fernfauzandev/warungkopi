#ifndef SCORING_H
#define SCORING_H

// Normalisasi BENEFIT min-maks dipakai bersama oleh modul M1 dan M2.
// Jika max == min, skor = 50.0 (hindari pembagian nol).
double normalizeBenefit(double x, double minVal, double maxVal);

#endif
