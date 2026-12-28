#pragma once

enum class SensorState { WarmingUp, Ready, Fault };

struct Measurement {
    SensorState state = SensorState::WarmingUp;
    float counts = 0;
    float cm = 0;
};

void sensorInit();
bool sensorUpdate(Measurement &reading);
