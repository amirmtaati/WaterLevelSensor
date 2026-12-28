#pragma once

enum class SensorState { WarmingUp, Ready, Fault };
enum class ZeroState { Idle, Sampling, Saved, Rejected };

struct Measurement {
    SensorState state = SensorState::WarmingUp;
    float counts = 0;
    float cm = 0;
    ZeroState zero = ZeroState::Idle;
    float dryCounts = 0; // Zero means use the original table
};

void sensorInit();
void requestZero(Measurement &reading);
// The live reading updates per sample. Returns true for each complete serial average.
bool sensorUpdate(Measurement &reading, float &averageCm);
