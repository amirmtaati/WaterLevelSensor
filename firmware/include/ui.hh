#pragma once

#include "button.hh"
#include "outputs.hh"

void uiInit();
void uiInput(ButtonEvent event, Settings &settings);
void uiUpdate(const Measurement &reading, const OutputState &output, const Settings &settings);
