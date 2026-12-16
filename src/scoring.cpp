#include "scoring.h"

double normalizeBenefit(double x, double minVal, double maxVal) {
    if (maxVal == minVal) {
        return 50.0; // semua record pada indikator ini mendapat skor 50
    }
    return 100.0 * (x - minVal) / (maxVal - minVal);
}
