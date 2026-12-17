#include "../src/ranking.h"
#include "../src/sort_search.h"
#include "../src/umkm.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct Row {
    std::string id;
    std::string nama;
    double m1 = 0.0;
    double m2 = 0.0;
    double s = 0.0;
};

// Selection sort manual desc by S, tie-break M1 desc, ID asc (aturan sama dengan proyek).
static bool better(const Row& a, const Row& b) {
    double ds = a.s - b.s;
    if (std::fabs(ds) > 1e-9) return ds > 0.0;
    double dm = a.m1 - b.m1;
    if (std::fabs(dm) > 1e-9) return dm > 0.0;
    return a.id < b.id; // asc
}

static void sortRows(std::vector<Row>& arr) {
    for (size_t i = 0; i < arr.size(); ++i) {
        size_t best = i;
        for (size_t j = i + 1; j < arr.size(); ++j) {
            if (better(arr[j], arr[best])) best = j;
        }
        if (best != i) {
            Row tmp = arr[i];
            arr[i] = arr[best];
            arr[best] = tmp;
        }
    }
}

static int rankOf(const std::vector<Row>& sorted, const std::string& id) {
    for (size_t i = 0; i < sorted.size(); ++i) {
        if (sorted[i].id == id) return static_cast<int>(i) + 1;
    }
    return -1;
}

// Spearman rho sederhana (tanpa tie correction kompleks; tie jarang, tapi dihitung dari rank).
static double spearman(const std::vector<int>& r1, const std::vector<int>& r2) {
    size_t n = r1.size();
    if (n < 2 || n != r2.size()) return 0.0;
    double sumD2 = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double d = static_cast<double>(r1[i] - r2[i]);
        sumD2 += d * d;
    }
    double nn = static_cast<double>(n);
    return 1.0 - (6.0 * sumD2) / (nn * (nn * nn - 1.0));
}

static void runScenario(const std::vector<Row>& base, double wM1, double wM2,
                        const std::vector<Row>& baselineSorted,
                        const std::vector<int>& baselineRanksByIdOrder,
                        const std::vector<std::string>& idOrder) {
    std::vector<Row> arr = base;
    for (size_t i = 0; i < arr.size(); ++i) {
        arr[i].s = wM1 * arr[i].m1 + wM2 * arr[i].m2;
    }
    sortRows(arr);

    std::cout << "\n=== Skenario WHAT-IF: S = " << std::fixed << std::setprecision(2) << wM1 << "*M1 + " << wM2 << "*M2 ===\n";
    std::cout << "Top 5:\n";
    std::cout << std::left << std::setw(6) << "Rank" << std::setw(10) << "ID" << std::setw(16) << "Nama"
              << std::right << std::setw(10) << "M1" << std::setw(10) << "M2" << std::setw(10) << "S" << "\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < arr.size() && i < 5; ++i) {
        std::cout << std::left << std::setw(6) << (i + 1)
                  << std::setw(10) << arr[i].id
                  << std::setw(16) << arr[i].nama
                  << std::right << std::setw(10) << arr[i].m1
                  << std::setw(10) << arr[i].m2
                  << std::setw(10) << arr[i].s << "\n";
    }

    // perbandingan dengan baseline
    int changed = 0;
    int top5Changed = 0;
    for (size_t i = 0; i < idOrder.size(); ++i) {
        int rb = baselineRanksByIdOrder[i];
        int rs = rankOf(arr, idOrder[i]);
        if (rb != rs) ++changed;
    }
    // top5 berubah?
    for (size_t i = 0; i < 5 && i < baselineSorted.size() && i < arr.size(); ++i) {
        if (baselineSorted[i].id != arr[i].id) { top5Changed = 1; break; }
    }
    // hitung pergeseran rank untuk semua record
    std::vector<int> rBase;
    std::vector<int> rScen;
    rBase.reserve(idOrder.size());
    rScen.reserve(idOrder.size());
    int maxShift = 0;
    std::string maxShiftId;
    for (size_t i = 0; i < idOrder.size(); ++i) {
        int rb = baselineRanksByIdOrder[i];
        int rs = rankOf(arr, idOrder[i]);
        rBase.push_back(rb);
        rScen.push_back(rs);
        int sh = std::abs(rb - rs);
        if (sh > maxShift) { maxShift = sh; maxShiftId = idOrder[i]; }
    }
    double rho = spearman(rBase, rScen);

    std::cout << "Record yang berpindah peringkat vs baseline: " << changed << " dari " << idOrder.size() << "\n";
    std::cout << "Top-5 berubah (komposisi/urutan): " << (top5Changed ? "YA" : "TIDAK") << "\n";
    std::cout << "Pergeseran peringkat maksimum: " << maxShift << " (ID=" << maxShiftId << ")\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Spearman rho (peringkat baseline vs skenario): " << rho << "\n";

    // tampilkan detail perubahan top5 baseline
    std::cout << "Posisi baseline top-5 pada skenario ini:\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < 5 && i < baselineSorted.size(); ++i) {
        int rs = rankOf(arr, baselineSorted[i].id);
        std::cout << "  " << baselineSorted[i].id << " baseline #" << (i+1) << " -> skenario #" << rs << "\n";
    }
}

int main() {
    const std::string path = "data/dataset_synthetic.csv";
    LoadResult lr = loadCsvTransactional(path);
    if (!lr.ok) {
        std::cerr << "ERROR load: " << lr.errorMessage << "\n";
        return 1;
    }
    std::string note;
    computeAllScores(lr.head, note); // skor M1/M2 dari aplikasi (baseline 0.50/0.50)
    std::cout << note << "\n";

    std::vector<Row> base;
    Node* cur = lr.head;
    while (cur != nullptr) {
        if (cur->data.status == "VALID") {
            Row r;
            r.id = cur->data.id;
            r.nama = cur->data.namaUsaha;
            r.m1 = cur->data.skorM1;
            r.m2 = cur->data.skorM2;
            r.s = cur->data.skorAkhir;
            base.push_back(r);
        }
        cur = cur->next;
    }
    clearList(lr.head, lr.tail);

    // baseline urut
    std::vector<Row> baseline = base;
    sortRows(baseline);

    // urutan id stabil untuk perbandingan
    std::vector<std::string> idOrder;
    for (size_t i = 0; i < base.size(); ++i) idOrder.push_back(base[i].id);

    std::vector<int> baselineRanks;
    for (size_t i = 0; i < idOrder.size(); ++i) baselineRanks.push_back(rankOf(baseline, idOrder[i]));

    std::cout << "\nBaseline (aplikasi): S = 0.50*M1 + 0.50*M2\n";
    std::cout << "Top 5 baseline:\n";
    std::cout << std::left << std::setw(6) << "Rank" << std::setw(10) << "ID" << std::setw(16) << "Nama"
              << std::right << std::setw(10) << "M1" << std::setw(10) << "M2" << std::setw(10) << "S" << "\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < baseline.size() && i < 5; ++i) {
        std::cout << std::left << std::setw(6) << (i+1)
                  << std::setw(10) << baseline[i].id
                  << std::setw(16) << baseline[i].nama
                  << std::right << std::setw(10) << baseline[i].m1
                  << std::setw(10) << baseline[i].m2
                  << std::setw(10) << baseline[i].s << "\n";
    }

    // skenario WHAT-IF (tidak mengubah aplikasi)
    runScenario(base, 0.40, 0.60, baseline, baselineRanks, idOrder);
    runScenario(base, 0.50, 0.50, baseline, baselineRanks, idOrder);
    runScenario(base, 0.60, 0.40, baseline, baselineRanks, idOrder);

    std::cout << "\nCatatan: analisis WHAT-IF saja; bobot baseline aplikasi tetap 0.50/0.50.\n";
    return 0;
}
