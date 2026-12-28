#include <Arduino.h>

#include "button.hh"
#include "config.hh"

void buttonInit() {
    pinMode(BUTTON_PIN, INPUT); // External pull-up on GPIO34
}

ButtonEvent buttonUpdate() {
    static bool last = HIGH, stable = HIGH, held = false;
    static unsigned long changedAt = 0, pressedAt = 0;

    const bool level = digitalRead(BUTTON_PIN);
    const unsigned long now = millis();
    if (level != last) {
        changedAt = now;
        last = level;
    }

    if (level != stable && now - changedAt >= DEBOUNCE_MS) {
        stable = level;
        if (stable == HIGH) return held ? ButtonEvent::None : ButtonEvent::Tap;
        pressedAt = now;
        held = false;
    }
    if (level == LOW && stable == LOW && !held && now - pressedAt >= ZERO_HOLD_MS) {
        held = true;
        return ButtonEvent::Hold;
    }
    return ButtonEvent::None;
}
