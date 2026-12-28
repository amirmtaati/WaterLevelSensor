#include <cassert>
#include "calibration.hh"

int main() {
    for (int i = 0; i <= lastPoint; ++i)
        assert(heightCm(levelCounts[i]) == 2.5f * i);

    assert(heightCm(650.0f) == 0.0f);
    assert(heightCm(200.25f) == 18.75f);
    assert(heightCm(180.0f) > 20.0f);

    for (int counts = 1; counts < 1022; ++counts)
        assert(heightCm(counts) >= heightCm(counts + 1));
}
