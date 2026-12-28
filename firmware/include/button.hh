#pragma once

enum class ButtonEvent { None, Tap, Hold };

void buttonInit();
ButtonEvent buttonUpdate();
