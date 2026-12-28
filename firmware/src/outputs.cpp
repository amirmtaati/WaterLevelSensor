#include <Arduino.h>

#include "config.hh"
#include "outputs.hh"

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

static Status statusFor(const Measurement &reading, Status previous) {
    if (reading.state == SensorState::Fault) return Status::Fault;
    if (reading.state == SensorState::WarmingUp) return Status::Starting;
    const float cm = reading.cm;
    if (cm >= HIGH_LEVEL_CM ||
        (previous == Status::High && cm >= HIGH_LEVEL_CM - LEVEL_HYSTERESIS_CM))
        return Status::High;
    if (reading.zero == ZeroState::Sampling) return Status::Zeroing;
    if (cm < 0.05f) return Status::Empty;
    if (cm <= LOW_LEVEL_CM ||
        (previous == Status::Low && cm < LOW_LEVEL_CM + LEVEL_HYSTERESIS_CM))
        return Status::Low;
    return Status::Normal;
}

Status outputsUpdate(const Measurement &reading) {
    static Status status = Status::Starting;
    static unsigned long entered = 0;
    static int lastMask = -1;
    const unsigned long now = millis();
    const Status next = statusFor(reading, status);
    if (next != status) {
        status = next;
        entered = now;
    }

    const unsigned long elapsed = now - entered;
    const bool fault = status == Status::Fault;
    const bool high = status == Status::High;
    const bool red = fault ? (elapsed % 400 < 200) : (high && elapsed % 1000 < 650);
    const bool green = status == Status::Normal;
    const bool blue = status == Status::Empty || (status == Status::Low && elapsed % 1600 < 800)
        || ((status == Status::Starting || status == Status::Zeroing) && elapsed % 300 < 150);
    // Brief entry alerts. No delay or repeating buzzer while the level stays high.
    const bool buzz = BUZZER_ENABLED && (fault || high)
        && (elapsed < 80 || (elapsed >= 180 && elapsed < 260) ||
            (fault && elapsed >= 360 && elapsed < 440));

    const int mask = red | (green << 1) | (blue << 2) | (buzz << 3);
    if (mask != lastMask) {
        digitalWrite(RED_LED_PIN, red);
        digitalWrite(GREEN_LED_PIN, green);
        digitalWrite(BLUE_LED_PIN, blue);
        digitalWrite(BUZZER_PIN, buzz);
        lastMask = mask;
    }
    return status;
}
