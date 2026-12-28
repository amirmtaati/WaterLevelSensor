#include <Arduino.h>

#include "config.hh"
#include "outputs.hh"

static constexpr uint32_t beepMs = 80;
static constexpr uint32_t beepPeriodMs = 180;
static_assert(ALARM_REPEAT_MS >= 2 * beepPeriodMs + beepMs, "Alarm repeat period too short");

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

static Status levelStatus(const Measurement &reading, Status previous, const Settings &settings) {
    if (reading.state == SensorState::Fault) return Status::Fault;
    if (reading.zero == ZeroState::Sampling) return Status::Zeroing;
    if (reading.state == SensorState::WarmingUp) return Status::Starting;

    const float cm = reading.cm;
    const float critical = settings.criticalHeightCm;
    if (cm >= critical ||
        (previous == Status::Critical && cm >= critical - CRITICAL_HYSTERESIS_CM))
        return Status::Critical;

    const float low = LOW_LEVEL_RATIO * settings.maxHeightCm;
    const float hysteresis = LOW_HYSTERESIS_RATIO * settings.maxHeightCm;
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
        case Status::Zeroing:  blue = elapsed % 300 < 150; break;
        case Status::Empty:    blue = true; break;
        case Status::Low:      blue = elapsed % 1600 < 800; break;
        case Status::Normal:   green = true; break;
        case Status::Critical: red = elapsed % 1000 < 500; break;
        case Status::Fault:    red = elapsed % 400 < 200; break;
    }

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

OutputState outputsUpdate(const Measurement &reading, const Settings &settings, bool tap) {
    static Status status = Status::Starting;
    static uint32_t entered = 0;
    static bool muted = false;

    const uint32_t now = millis();
    const Status next = levelStatus(reading, status, settings);
    if (next != status) {
        status = next;
        entered = now;
        muted = false; // A distinct alarm always re-arms the buzzer.
    }

    const bool alarm = isAlarm(status);
    const bool acknowledged = tap && BUZZER_ENABLED && alarm && !muted;
    if (acknowledged) muted = true;

    const uint32_t elapsed = now - entered;
    const uint32_t phase = elapsed % ALARM_REPEAT_MS;
    const unsigned beeps = status == Status::Fault ? 3 : 2;
    const bool buzzing = BUZZER_ENABLED && alarm && !muted &&
                         phase < (beeps - 1) * beepPeriodMs + beepMs &&
                         phase % beepPeriodMs < beepMs;

    setIndicators(status, elapsed, buzzing);
    return {status, muted, acknowledged};
}
