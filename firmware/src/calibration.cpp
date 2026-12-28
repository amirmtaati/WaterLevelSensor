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
    if (dryCounts < minDryCounts || dryCounts > maxDryCounts || counts <= levelCounts[2])
        return heightCm(counts);

    // Re-anchor the two shallow-water segments. Keep the 5 cm point fixed.
    const float dryEdge = dryCounts - dryDeadbandCounts;
    if (counts >= dryEdge) return 0.0f;

    const float middle = interpolate(levelCounts[1], levelCounts[2], levelCounts[0],
                                     levelCounts[2], dryCounts);
    if (counts >= middle)
        return interpolate(counts, dryEdge, middle, 0.0f, levelStepCm);
    return interpolate(counts, middle, levelCounts[2], levelStepCm, 2 * levelStepCm);
}
