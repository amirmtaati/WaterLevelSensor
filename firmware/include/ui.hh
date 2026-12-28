#pragma once

#include "button.hh"
#include "outputs.hh"

void uiInit();
void uiInput(ButtonEvent event, unsigned &maxHeightCm);
void uiUpdate(const Measurement &reading, Status status, unsigned maxHeightCm);
