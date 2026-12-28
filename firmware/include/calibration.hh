#pragma once

// Reference counts at 0, 2.5, 5, ... 20 cm.
constexpr float levelCounts[] = {
    607.0f, 588.2f, 409.5f, 345.5f, 295.5f, 262.5f, 235.7f, 210.5f, 190.0f
};
constexpr float levelStepCm = 2.5f;
constexpr int lastPoint = sizeof(levelCounts) / sizeof(levelCounts[0]) - 1;
constexpr float fullCm = levelStepCm * lastPoint;

constexpr float minDryCounts = 570.0f;
constexpr float maxDryCounts = 640.0f;
// Empty count measured immediately after withdrawing the fully immersed probe.
constexpr float wetEmptyCounts = 576.0f;
constexpr float dryDeadbandCounts = 3.0f;
static_assert(minDryCounts - dryDeadbandCounts > levelCounts[2] &&
              wetEmptyCounts >= minDryCounts && wetEmptyCounts <= maxDryCounts,
              "Invalid empty-water calibration");

// Least squares on the nine points, using x = 1/counts.
constexpr float reciprocalGain = 5294.14787f;
constexpr float reciprocalOffset = -7.72595917f;

float linearizedHeightCm(float counts); // Analytical reference fit
float heightCm(float counts);
float calibratedHeight(float counts, float dryCounts);
