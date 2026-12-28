#include "utils.hh"


bool buttonClicked(int BTN_PIN) {
    static bool lastReading = HIGH;
    static bool stableState = HIGH;
    static unsigned long lastChange = 0;

    bool currentReading = digitalRead(BTN_PIN);
    unsigned long now = millis();

    if (currentReading != lastReading) {
        lastChange = now;
        lastReading = currentReading;
    }

    if (now - lastChange >= DEBOUNCE_MS) {
        if (currentReading != stableState) {
            stableState = currentReading;

            return stableState == LOW;
        }
    }

    return false;
}