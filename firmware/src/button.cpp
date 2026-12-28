#include <Arduino.h>

#include "button.hh"
#include "config.hh"

static bool lastLevel = HIGH;
static bool stableLevel = HIGH;
static bool armed = false;
static bool holdSent = false;
static uint32_t changedAt = 0;
static uint32_t pressedAt = 0;

void buttonInit() {
    pinMode(BUTTON_PIN, INPUT);
    lastLevel = stableLevel = digitalRead(BUTTON_PIN);
    changedAt = millis();
    // Require a release if the button was held during power-up.
    armed = stableLevel == HIGH;
}

ButtonEvent buttonUpdate() {
    const uint32_t now = millis();
    const bool level = digitalRead(BUTTON_PIN);
    if (level != lastLevel) {
        lastLevel = level;
        changedAt = now;
    }

    if (level != stableLevel && now - changedAt >= DEBOUNCE_MS) {
        stableLevel = level;
        if (stableLevel == HIGH) {
            const bool tapped = armed && !holdSent;
            armed = true;
            return tapped ? ButtonEvent::Tap : ButtonEvent::None;
        }
        pressedAt = now;
        holdSent = false;
    }

    if (armed && level == LOW && stableLevel == LOW && !holdSent &&
        now - pressedAt >= BUTTON_HOLD_MS) {
        holdSent = true;
        return ButtonEvent::Hold;
    }
    return ButtonEvent::None;
}
