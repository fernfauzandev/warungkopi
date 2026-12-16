#include "m1.h"

#include <cmath>

bool m1WeightsAreValid() {
    // 0.50 + 0.30 + 0.20 harus tepat 100% (1.0); toleransi kecil untuk aritmetik desimal.
    return std::fabs(M1_TOTAL_WEIGHT - 1.0) <= 1e-12;
}

double normalizeBenefit(double x, double minVal, double maxVal) {
    if (maxVal == minVal) {
        return 50.0; // semua record pada indikator ini diberi skor 50, tanpa pembagian nol
    }
    return 100.0 * (x - minVal) / (maxVal - minVal);
}

double scoreJumlahPenjualan(double x, double minVal, double maxVal) {
    return normalizeBenefit(x, minVal, maxVal);
}

double scorePertumbuhan(double x, double minVal, double maxVal) {
    // Pertumbuhan negatif tetap VALID dan dinormalisasi sebagai BENEFIT biasa.
    return normalizeBenefit(x, minVal, maxVal);
}

double scoreFrekuensi(double x, double minVal, double maxVal) {
    return normalizeBenefit(x, minVal, maxVal);
}

void computeM1Scores(Node* head) {
    if (!m1WeightsAreValid()) {
        return; // guard: bobot tidak valid => jangan menulis skor
    }

    bool haveValid = false;
    double minJual = 0.0, maxJual = 0.0;
    double minTumbuh = 0.0, maxTumbuh = 0.0;
    double minFreq = 0.0, maxFreq = 0.0;

    // Traversal pointer pertama: kumpulkan min/max HANYA dari record VALID.
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            const double freq = static_cast<double>(c.frekuensiTransaksi);
            if (!haveValid) {
                minJual = maxJual = c.jumlahPenjualan;
                minTumbuh = maxTumbuh = c.pertumbuhanPenjualan;
                minFreq = maxFreq = freq;
                haveValid = true;
            } else {
                if (c.jumlahPenjualan < minJual) minJual = c.jumlahPenjualan;
                if (c.jumlahPenjualan > maxJual) maxJual = c.jumlahPenjualan;
                if (c.pertumbuhanPenjualan < minTumbuh) minTumbuh = c.pertumbuhanPenjualan;
                if (c.pertumbuhanPenjualan > maxTumbuh) maxTumbuh = c.pertumbuhanPenjualan;
                if (freq < minFreq) minFreq = freq;
                if (freq > maxFreq) maxFreq = freq;
            }
        }
        cur = cur->next;
    }

    if (!haveValid) {
        return; // tidak ada record VALID: tidak mengubah apa pun (termasuk node non-VALID)
    }

    // Traversal kedua: isi skorM1 pada record VALID saja, presisi penuh (tanpa pembulatan).
    cur = head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            const Candidate& c = cur->data;
            const double sJual = scoreJumlahPenjualan(c.jumlahPenjualan, minJual, maxJual);
            const double sTumbuh = scorePertumbuhan(c.pertumbuhanPenjualan, minTumbuh, maxTumbuh);
            const double sFreq = scoreFrekuensi(static_cast<double>(c.frekuensiTransaksi),
                                                minFreq, maxFreq);
            cur->data.skorM1 = M1_WEIGHT_JUMLAH_PENJUALAN * sJual
                             + M1_WEIGHT_PERTUMBUHAN * sTumbuh
                             + M1_WEIGHT_FREKUENSI * sFreq;
        }
        cur = cur->next;
    }
}
