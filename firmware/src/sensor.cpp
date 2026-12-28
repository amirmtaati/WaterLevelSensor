#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>

#include "calibration.hh"
#include "config.hh"
#include "sensor.hh"

static constexpr unsigned long retryMs = 2000;
static constexpr unsigned long settleMs = 1000;
static constexpr float smoothing = 0.2f;

static Adafruit_MPR121 mpr;
static bool running = false;
static unsigned long lastSample = 0;
static unsigned long lastAttempt = 0;
static unsigned long sum = 0;
static unsigned int samples = 0;

void sensorInit() {
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setTimeOut(25);
}

static bool startProbe() {
    if (!mpr.begin(MPR_ADDR)) return false;

    mpr.writeRegister(MPR121_ECR, 0x00);
    mpr.writeRegister(MPR121_AUTOCONFIG0, 0x00);
    mpr.writeRegister(MPR121_CONFIG1, MPR_CONFIG1);
    mpr.writeRegister(MPR121_CONFIG2, MPR_CONFIG2);
    mpr.writeRegister(MPR121_ECR, 0x81); // Only ELE0

    return mpr.readRegister8(MPR121_CONFIG1) == MPR_CONFIG1 &&
           mpr.readRegister8(MPR121_CONFIG2) == MPR_CONFIG2 &&
           mpr.readRegister8(MPR121_ECR) == 0x81;
}

static void updateLiveReading(Measurement &reading, uint16_t value) {
    // Smooth the live view, starting fresh after each sensor restart.
    if (reading.state == SensorState::WarmingUp)
        reading.counts = value;
    else
        reading.counts += smoothing * (value - reading.counts);
    reading.cm = heightCm(reading.counts);
    reading.state = SensorState::Ready;
}

static bool updateAverage(uint16_t value, float &averageCm) {
    sum += value;
    if (++samples < SAMPLE_COUNT) return false;
    averageCm = heightCm(float(sum) / SAMPLE_COUNT);
    sum = samples = 0;
    return true;
}

bool sensorUpdate(Measurement &reading, float &averageCm) {
    unsigned long now = millis();
    if (!running) {
        if (reading.state == SensorState::Fault && now - lastAttempt < retryMs)
            return false;

        running = startProbe();
        lastAttempt = lastSample = millis();
        sum = samples = 0;
        reading.state = running ? SensorState::WarmingUp : SensorState::Fault;
        return false;
    }

    if (now - lastSample < SAMPLE_INTERVAL_MS) return false;
    lastSample = now;
    if (reading.state == SensorState::WarmingUp && now - lastAttempt < settleMs)
        return false; // Let the filters settle

    uint16_t value = mpr.filteredData(0);
    // Reject saturation and failed I2C reads (0xFFFF from Adafruit BusIO).
    if (value == 0 || value >= 1023) {
        running = false;
        lastAttempt = now;
        reading.state = SensorState::Fault;
        return false;
    }

    updateLiveReading(reading, value);
    return updateAverage(value, averageCm);
}
