#pragma once

enum class SensorState { WarmingUp, Ready, Fault };
enum class ZeroState { Idle, Sampling, Saved, Rejected };

struct Measurement {
    SensorState state = SensorState::WarmingUp;
    ZeroState zero = ZeroState::Idle;
    float counts = 0;
    float cm = 0;
    float dryCounts = 0; // Zero means use the original calibration
};

void sensorInit(Measurement &reading);
void requestZero(Measurement &reading);

// Update the live reading when a sample is due.
// Return true only when a complete, valid average is available.
bool sensorUpdate(Measurement &reading, float &averageCm);
