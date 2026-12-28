#include <Arduino.h>

#include "button.hh"
#include "config.hh"

void buttonInit() {
    pinMode(BUTTON_PIN, INPUT); // External pull-up on GPIO34
}

bool buttonClicked() {
    static bool lastLevel = HIGH;
    static bool stableLevel = HIGH;
    static unsigned long changedAt = 0;

    const bool level = digitalRead(BUTTON_PIN);
    const unsigned long now = millis();
    if (level != lastLevel) {
        changedAt = now;
        lastLevel = level;
    }

    if (level == stableLevel || now - changedAt < DEBOUNCE_MS) return false;

    stableLevel = level;
    return level == LOW;
}
