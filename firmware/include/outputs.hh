#pragma once

#include "sensor.hh"
#include "settings.hh"

enum class Status { Starting, Zeroing, Empty, Low, Normal, Critical, Fault };

struct OutputState {
    Status status;
    bool muted;
    bool acknowledged; // The current tap was used to mute an alarm.
};

inline bool isAlarm(Status status) {
    return status == Status::Critical || status == Status::Fault;
}

void outputsInit();
OutputState outputsUpdate(const Measurement &reading, const Settings &settings, bool tap);
