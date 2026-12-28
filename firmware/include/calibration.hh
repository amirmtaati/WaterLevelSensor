#pragma once

// Averaged ELE0 counts with the probe installed, at 0, 2.5, ... 20 cm.
constexpr float levelCounts[] = {
    607.0f, 588.2f, 409.5f, 345.5f, 295.5f, 262.5f, 235.7f, 210.5f, 190.0f
};
constexpr float levelStepCm = 2.5f;
constexpr int lastPoint = sizeof(levelCounts) / sizeof(levelCounts[0]) - 1;

inline float heightCm(float counts) {
    if (counts >= levelCounts[0]) return 0.0f;

    // Use the last segment for estimates above the measured range.
    int i = 0;
    while (i < lastPoint - 1 && counts < levelCounts[i + 1]) ++i;

    float fraction = (levelCounts[i] - counts) / (levelCounts[i] - levelCounts[i + 1]);
    return levelStepCm * (i + fraction);
}
