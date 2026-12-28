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
    uiInit();
    sensorInit(reading);
}

void loop() {
    const ButtonEvent event = buttonUpdate();
    if (event == ButtonEvent::Hold) requestZero(reading);

    float averageCm;
    if (sensorUpdate(reading, averageCm)) Serial.println(averageCm, 2);

    const Status status = outputsUpdate(reading);
    uiUpdate(reading, status, event == ButtonEvent::Tap);
}
