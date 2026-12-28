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

void outputsUpdate(SensorState state) {
    digitalWrite(RED_LED_PIN, state == SensorState::Fault);
    digitalWrite(GREEN_LED_PIN, state == SensorState::Ready);
}
