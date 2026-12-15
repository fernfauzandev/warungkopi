#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

struct Candidate {
    std::string id;
    std::string namaUsaha;
    double jumlahPenjualan;
    double pertumbuhanPenjualan;
    int frekuensiTransaksi;
    double pendapatan;
    double totalBiaya;
    double keuntunganBersih;
    double efisiensiBiaya;
    double marginKeuntungan;
    std::string status;
    std::string catatanStatus;
};

static std::string makeId(int n) {
    std::ostringstream oss;
    oss << "UMKM" << std::setw(3) << std::setfill('0') << n;
    return oss.str();
}

int main() {
    const int SEED = 42;
    const int N = 30;
    std::mt19937 rng(SEED);

    std::uniform_int_distribution<int> distJual(20, 500);
    std::uniform_real_distribution<double> distNoiseTumbuh(-8.0, 8.0);
    std::uniform_real_distribution<double> distHarga(25000.0, 120000.0);
    std::uniform_real_distribution<double> distCostRatio(0.45, 1.25); // >1.0 memungkinkan rugi
    std::uniform_real_distribution<double> distNoiseFreq(-3.0, 3.0);

    std::vector<Candidate> rows;
    rows.reserve(N);

    for (int i = 1; i <= N; ++i) {
        Candidate c;
        c.id = makeId(i);
        c.namaUsaha = "UMKM_Fiktif_" + std::to_string(i);

        // Variasi terkontrol untuk uji batas/tie/negatif (tetap seed-driven secara keseluruhan)
        if (i == 1) {
            c.jumlahPenjualan = 20;              // batas bawah
            c.pertumbuhanPenjualan = -20.0;      // pertumbuhan negatif
            c.frekuensiTransaksi = 5;            // rendah
            c.pendapatan = 1500000.0;
            c.totalBiaya = 1875000.0;            // rugi
        } else if (i == 2) {
            c.jumlahPenjualan = 500;             // batas atas
            c.pertumbuhanPenjualan = 35.0;       // tinggi
            c.frekuensiTransaksi = 120;          // tinggi
            c.pendapatan = 60000000.0;
            c.totalBiaya = 36000000.0;           // untung besar
        } else if (i == 3) {
            c.jumlahPenjualan = 200;             // tie-case base
            c.pertumbuhanPenjualan = 5.0;
            c.frekuensiTransaksi = 40;
            c.pendapatan = 10000000.0;
            c.totalBiaya = 8000000.0;
        } else if (i == 4) {
            // tie dengan i==3 pada S dan M1 (nilai sumber sama persis) -> tie-break ke ID asc
            c.jumlahPenjualan = 200;
            c.pertumbuhanPenjualan = 5.0;
            c.frekuensiTransaksi = 40;
            c.pendapatan = 10000000.0;
            c.totalBiaya = 8000000.0;
        } else if (i == 5) {
            c.jumlahPenjualan = 80;
            c.pertumbuhanPenjualan = -5.0;       // pertumbuhan negatif (masih VALID)
            c.frekuensiTransaksi = 20;
            c.pendapatan = 5000000.0;
            c.totalBiaya = 5750000.0;            // rugi (VALID)
        } else {
            c.jumlahPenjualan = distJual(rng);
            // hubungan wajar: penjualan lebih tinggi cenderung pertumbuhan lebih baik, plus noise
            double baseGrowth = ((c.jumlahPenjualan - 260.0) / 260.0) * 20.0; // sekitar -20..+18
            c.pertumbuhanPenjualan = baseGrowth + distNoiseTumbuh(rng);
            if (c.pertumbuhanPenjualan < -30.0) c.pertumbuhanPenjualan = -30.0;
            if (c.pertumbuhanPenjualan > 40.0) c.pertumbuhanPenjualan = 40.0;

            int freqBase = static_cast<int>(c.jumlahPenjualan / 4.0);
            int freqNoise = static_cast<int>(distNoiseFreq(rng));
            c.frekuensiTransaksi = freqBase + freqNoise;
            if (c.frekuensiTransaksi < 1) c.frekuensiTransaksi = 1;

            double harga = distHarga(rng);
            c.pendapatan = c.jumlahPenjualan * harga;
            double ratio = distCostRatio(rng);
            // sedikit kaitkan rasio biaya dengan pertumbuhan negatif (tekanan margin) tanpa kausalitas empiris
            if (c.pertumbuhanPenjualan < 0) ratio += 0.05;
            c.totalBiaya = c.pendapatan * ratio;
        }

        // Turunan dihitung (bukan diacak terpisah)
        c.keuntunganBersih = c.pendapatan - c.totalBiaya;
        // Guard (seharusnya tidak terjadi karena konstruksi di atas)
        if (c.totalBiaya == 0.0 || c.pendapatan == 0.0) {
            c.efisiensiBiaya = 0.0;
            c.marginKeuntungan = 0.0;
            c.status = "INVALID";
            c.catatanStatus = "totalBiaya/pendapatan nol";
        } else {
            c.efisiensiBiaya = (c.keuntunganBersih / c.totalBiaya) * 100.0;
            c.marginKeuntungan = (c.keuntunganBersih / c.pendapatan) * 100.0;
            c.status = "VALID";
            c.catatanStatus = "";
        }

        // Validasi rentang dasar (semua harus VALID dalam 30 record utama)
        if (c.jumlahPenjualan < 0 || c.frekuensiTransaksi < 0 || c.pendapatan < 0 || c.totalBiaya < 0) {
            c.status = "INVALID";
            c.catatanStatus = "nilai negatif tidak valid";
        }

        rows.push_back(c);
    }

    std::ofstream out("data/dataset_synthetic.csv");
    if (!out) {
        std::cerr << "Gagal membuka data/dataset_synthetic.csv untuk tulis\n";
        return 1;
    }

    out << "id,namaUsaha,jumlahPenjualan,pertumbuhanPenjualan,frekuensiTransaksi,"
           "pendapatan,totalBiaya,keuntunganBersih,efisiensiBiaya,marginKeuntungan,"
           "status,catatanStatus,data_origin,seed\n";
    out << std::fixed << std::setprecision(2);
    for (const auto &c : rows) {
        out << c.id << ','
            << c.namaUsaha << ','
            << c.jumlahPenjualan << ','
            << c.pertumbuhanPenjualan << ','
            << c.frekuensiTransaksi << ','
            << c.pendapatan << ','
            << c.totalBiaya << ','
            << c.keuntunganBersih << ','
            << c.efisiensiBiaya << ','
            << c.marginKeuntungan << ','
            << c.status << ','
            << c.catatanStatus << ','
            << "SYNTHETIC" << ','
            << SEED << "\n";
    }

    std::cout << "OK: wrote " << rows.size() << " rows to data/dataset_synthetic.csv (seed=" << SEED << ")\n";
    return 0;
}
