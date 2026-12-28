#include <Arduino.h>

#include "button.hh"
#include "outputs.hh"
#include "sensor.hh"
#include "ui.hh"

static Measurement reading;

void setup() {
    Serial.begin(115200);
    outputsInit();
    buttonInit();
    sensorInit();
    uiInit();
}

void loop() {
    const bool clicked = buttonClicked();
    const SensorState previous = reading.state;
    float averageCm;
    if (sensorUpdate(reading, averageCm)) Serial.println(averageCm, 2);

    if (reading.state != previous) outputsUpdate(reading.state);
    uiUpdate(reading, clicked);
}
