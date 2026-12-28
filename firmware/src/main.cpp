#include <Arduino.h>

#include "button.hh"
#include "outputs.hh"
#include "sensor.hh"
#include "settings.hh"
#include "ui.hh"

static Measurement reading;
static Settings settings;

void setup() {
    Serial.begin(115200);
    outputsInit();
    buttonInit();
    uiInit();
    sensorInit(reading);
}

void loop() {
    const ButtonEvent event = buttonUpdate();
    if (event == ButtonEvent::Hold) uiInput(event, settings);

    float averageCm;
    if (sensorUpdate(reading, averageCm)) Serial.println(averageCm, 2);

    const OutputState output = outputsUpdate(reading, settings, event == ButtonEvent::Tap);
    if (event == ButtonEvent::Tap && !output.acknowledged) uiInput(event, settings);
    uiUpdate(reading, output, settings);
}
