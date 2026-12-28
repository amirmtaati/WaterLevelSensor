#pragma once

enum class SensorState { WarmingUp, Ready, Fault };

struct Measurement {
    SensorState state = SensorState::WarmingUp;
    float counts = 0;
    float cm = 0;
};

void sensorInit();
// The live reading updates per sample. Returns true for each complete serial average.
bool sensorUpdate(Measurement &reading, float &averageCm);
