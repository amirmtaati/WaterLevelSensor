#include <Arduino.h>

#include "button.hh"
#include "config.hh"
#include "outputs.hh"
#include "sensor.hh"
#include "ui.hh"

static Measurement reading;
static unsigned maxHeightCm = DEFAULT_MAX_HEIGHT_CM;

void setup() {
    Serial.begin(115200);
    outputsInit();
    buttonInit();
    uiInit();
    sensorInit(reading);
}

void loop() {
    uiInput(buttonUpdate(), maxHeightCm);

    float averageCm;
    if (sensorUpdate(reading, averageCm)) Serial.println(averageCm, 2);

    const Status status = outputsUpdate(reading, maxHeightCm);
    uiUpdate(reading, status, maxHeightCm);
}
