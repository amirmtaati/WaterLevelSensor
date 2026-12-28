#include <cassert>
#include <cmath>
#include "calibration.hh"

int main() {
    for (int i = 0; i <= lastPoint; ++i)
        assert(heightCm(levelCounts[i]) == 2.5f * i);

    assert(heightCm(650.0f) == 0.0f);
    assert(heightCm(200.25f) == 18.75f);
    assert(heightCm(180.0f) > 20.0f);

    // Independent check of the reciprocal fit against the nine references.
    float squaredError = 0;
    for (int i = 0; i <= lastPoint; ++i) {
        const float error = linearizedHeightCm(levelCounts[i]) - levelStepCm * i;
        squaredError += error * error;
    }
    const float rmse = std::sqrt(squaredError / (lastPoint + 1));
    assert(std::fabs(rmse - 0.54547f) < 0.001f);
    assert(std::isnan(linearizedHeightCm(0)));

    const float dry = 588.2f;
    assert(calibratedHeight(dry, 0) == 2.5f);
    assert(calibratedHeight(dry, dry) == 0);
    assert(calibratedHeight(dry - 3, dry) == 0);
    assert(calibratedHeight(dry - 4, dry) > 0);
    for (int i = 2; i <= lastPoint; ++i)
        assert(calibratedHeight(levelCounts[i], dry) == heightCm(levelCounts[i]));

    for (int baseline = 570; baseline <= 640; ++baseline)
        for (int n = 4000; n < 6500; ++n)
            assert(calibratedHeight(n / 10.f, baseline) >=
                   calibratedHeight((n + 1) / 10.f, baseline));

    for (int counts = 1; counts < 1022; ++counts)
        assert(heightCm(counts) >= heightCm(counts + 1));
}
