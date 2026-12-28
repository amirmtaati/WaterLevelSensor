#pragma once

#include "sensor.hh"

enum class Status { Starting, Zeroing, Empty, Low, Normal, High, Fault };

void outputsInit();
Status outputsUpdate(const Measurement &reading, unsigned maxHeightCm);
