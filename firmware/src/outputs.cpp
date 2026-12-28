#include <Arduino.h>

#include "config.hh"
#include "outputs.hh"

static constexpr uint32_t beepMs = 80;
static constexpr uint32_t beepPeriodMs = 180;

static void initLow(int pin) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}

void outputsInit() {
    initLow(RED_LED_PIN);
    initLow(GREEN_LED_PIN);
    initLow(BLUE_LED_PIN);
    initLow(BUZZER_PIN);
}

static Status levelStatus(const Measurement &reading, Status previous, unsigned maxHeightCm) {
    if (reading.state == SensorState::Fault) return Status::Fault;
    if (reading.zero == ZeroState::Sampling) return Status::Zeroing;
    if (reading.state == SensorState::WarmingUp) return Status::Starting;

    const float cm = reading.cm;
    const float high = HIGH_LEVEL_RATIO * maxHeightCm;
    const float low = LOW_LEVEL_RATIO * maxHeightCm;
    const float hysteresis = LEVEL_HYSTERESIS_RATIO * maxHeightCm;
    if (cm >= high ||
        (previous == Status::High && cm >= high - hysteresis))
        return Status::High;

    if (cm < 0.05f) return Status::Empty;
    if (cm <= low ||
        (previous == Status::Low && cm < low + hysteresis))
        return Status::Low;
    return Status::Normal;
}

static void setIndicators(Status status, uint32_t elapsed, bool buzzing) {
    bool red = false, green = false, blue = false;

    switch (status) {
        case Status::Starting:
        case Status::Zeroing: blue = elapsed % 300 < 150; break;
        case Status::Empty:   blue = true; break;
        case Status::Low:     blue = elapsed % 1600 < 800; break;
        case Status::Normal:  green = true; break;
        case Status::High:    red = elapsed % 1000 < 650; break;
        case Status::Fault:   red = elapsed % 400 < 200; break;
    }

    // Write only on change.
    static bool oldRed = false, oldGreen = false, oldBlue = false, oldBuzz = false;
    if (red != oldRed) digitalWrite(RED_LED_PIN, red);
    if (green != oldGreen) digitalWrite(GREEN_LED_PIN, green);
    if (blue != oldBlue) digitalWrite(BLUE_LED_PIN, blue);
    if (buzzing != oldBuzz) digitalWrite(BUZZER_PIN, buzzing);
    oldRed = red;
    oldGreen = green;
    oldBlue = blue;
    oldBuzz = buzzing;
}

Status outputsUpdate(const Measurement &reading, unsigned maxHeightCm) {
    static Status status = Status::Starting;
    static uint32_t entered = 0;
    static bool alertActive = false;

    const uint32_t now = millis();
    const Status next = levelStatus(reading, status, maxHeightCm);
    if (next != status) {
        status = next;
        entered = now;
        alertActive = BUZZER_ENABLED && (status == Status::Fault || status == Status::High);
    }

    const uint32_t elapsed = now - entered;
    const unsigned beeps = status == Status::Fault ? 3 : 2;
    if (elapsed >= (beeps - 1) * beepPeriodMs + beepMs) alertActive = false;
    const bool buzzing = alertActive && elapsed % beepPeriodMs < beepMs;

    setIndicators(status, elapsed, buzzing);
    return status;
}
