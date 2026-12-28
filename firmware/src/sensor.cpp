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
static uint16_t lowest, highest;
static unsigned long feedbackAt;

void requestZero(Measurement &reading) {
    if (reading.state != SensorState::Ready) return;
    reading.zero = ZeroState::Sampling;
    sum = samples = 0;
    lowest = 1023;
    highest = 0;
}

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
    reading.cm = calibratedHeight(reading.counts, reading.dryCounts);
    reading.state = SensorState::Ready;
}

static bool updateAverage(Measurement &reading, uint16_t value, float &averageCm) {
    if (reading.zero == ZeroState::Sampling) {
        if (value < lowest) lowest = value;
        if (value > highest) highest = value;
    }
    sum += value;
    if (++samples < SAMPLE_COUNT) return false;
    const float mean = float(sum) / SAMPLE_COUNT;
    if (reading.zero == ZeroState::Sampling) {
        // Reject moving water and readings far from the original empty point.
        if (highest - lowest <= 8 && mean >= minDryCounts && mean <= maxDryCounts) {
            reading.dryCounts = mean;
            reading.counts = mean;
            reading.cm = 0;
            reading.zero = ZeroState::Saved;
        } else {
            reading.zero = ZeroState::Rejected;
        }
        feedbackAt = millis();
    }
    averageCm = calibratedHeight(mean, reading.dryCounts);
    sum = samples = 0;
    return true;
}

bool sensorUpdate(Measurement &reading, float &averageCm) {
    unsigned long now = millis();
    if ((reading.zero == ZeroState::Saved || reading.zero == ZeroState::Rejected) &&
        now - feedbackAt >= 1800UL) reading.zero = ZeroState::Idle;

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
        reading.zero = ZeroState::Idle;
        running = false;
        lastAttempt = now;
        reading.state = SensorState::Fault;
        return false;
    }

    updateLiveReading(reading, value);
    return updateAverage(reading, value, averageCm);
}
