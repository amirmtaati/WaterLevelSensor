#include <cmath>

#include "calibration.hh"

static float interpolate(float x, float x0, float x1, float y0, float y1) {
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

float linearizedHeightCm(float counts) {
    return counts > 0 ? reciprocalGain / counts + reciprocalOffset : NAN;
}

float heightCm(float counts) {
    if (counts >= levelCounts[0]) return 0.0f;

    // Extrapolate with the last segment when below the calibrated counts.
    int i = 0;
    while (i < lastPoint - 1 && counts < levelCounts[i + 1]) ++i;
    return interpolate(counts, levelCounts[i], levelCounts[i + 1],
                       levelStepCm * i, levelStepCm * (i + 1));
}

float calibratedHeight(float counts, float dryCounts) {
    if (counts <= levelCounts[2]) return heightCm(counts);

    // A wet but empty probe can read lower than the original 2.5 cm point.
    // Prefer empty detection; only use a lower, valid startup reference.
    float empty = wetEmptyCounts;
    if (dryCounts >= minDryCounts && dryCounts <= maxDryCounts && dryCounts < empty)
        empty = dryCounts;

    const float dryEdge = empty - dryDeadbandCounts;
    if (counts >= dryEdge) return 0.0f;

    // Rebuild only the shallow segment to the original 5 cm reference.
    return interpolate(counts, dryEdge, levelCounts[2], 0.0f, 2 * levelStepCm);
}
