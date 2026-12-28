#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>

#include "calibration.hh"
#include "config.hh"
#include "sensor.hh"

struct SampleBatch {
    uint32_t sum = 0;
    unsigned count = 0;
    uint16_t lowest = 1023;
    uint16_t highest = 0;
};

static Adafruit_MPR121 mpr;
static SampleBatch batch;
static uint32_t lastSample = 0;
static uint32_t lastAttempt = 0;
static uint32_t feedbackAt = 0;
static bool startupZeroDone = false;

static bool registersValid() {
    return mpr.readRegister8(MPR121_ECR) == 0x81 &&
           mpr.readRegister8(MPR121_CONFIG1) == MPR_CONFIG1 &&
           mpr.readRegister8(MPR121_CONFIG2) == MPR_CONFIG2 &&
           mpr.readRegister8(MPR121_AUTOCONFIG0) == 0;
}

static bool startProbe() {
    // Explicitly use the project pins, including after a bus error.
    if (!Wire.begin(SDA_PIN, SCL_PIN)) return false;
    Wire.setTimeOut(SENSOR_TIMEOUT_MS);
    if (!mpr.begin(MPR_ADDR)) return false;

    mpr.writeRegister(MPR121_ECR, 0);
    mpr.writeRegister(MPR121_AUTOCONFIG0, 0);
    mpr.writeRegister(MPR121_CONFIG1, MPR_CONFIG1);
    mpr.writeRegister(MPR121_CONFIG2, MPR_CONFIG2);
    mpr.writeRegister(MPR121_ECR, 0x81); // Enable ELE0 only
    return registersValid();
}

static void clearReading(Measurement &reading, SensorState state) {
    reading.state = state;
    reading.zero = ZeroState::Idle;
    reading.counts = reading.cm = 0;
    batch = SampleBatch{};
}

void sensorInit(Measurement &reading) {
    const bool ready = startProbe();
    lastAttempt = lastSample = millis();
    clearReading(reading, ready ? SensorState::WarmingUp : SensorState::Fault);
    if (ready && !startupZeroDone) reading.zero = ZeroState::Sampling;
}

static void addSample(uint16_t value) {
    batch.sum += value;
    ++batch.count;
    if (value < batch.lowest) batch.lowest = value;
    if (value > batch.highest) batch.highest = value;
}

static void updateLiveReading(Measurement &reading, uint16_t value) {
    if (reading.state == SensorState::WarmingUp)
        reading.counts = value;
    else
        reading.counts += LIVE_SMOOTHING * (value - reading.counts);

    reading.cm = calibratedHeight(reading.counts, reading.dryCounts);
    reading.state = SensorState::Ready;
}

static void finishZero(Measurement &reading, float mean) {
    const bool stable = unsigned(batch.highest - batch.lowest) <= ZERO_MAX_SPREAD;
    if (stable && mean >= minDryCounts && mean <= maxDryCounts) {
        reading.dryCounts = mean;
        reading.zero = ZeroState::Saved;
    } else {
        reading.zero = ZeroState::Rejected;
    }
    reading.counts = mean;
    reading.cm = calibratedHeight(mean, reading.dryCounts);
    reading.state = SensorState::Ready;
    startupZeroDone = true;
    feedbackAt = millis();
}

static bool sensorFault(Measurement &reading) {
    clearReading(reading, SensorState::Fault);
    lastAttempt = millis();
    return false;
}

bool sensorUpdate(Measurement &reading, float &averageCm) {
    const uint32_t now = millis();

    if (reading.state == SensorState::Fault) {
        if (now - lastAttempt >= SENSOR_RETRY_MS) sensorInit(reading);
        return false;
    }

    if ((reading.zero == ZeroState::Saved || reading.zero == ZeroState::Rejected) &&
        now - feedbackAt >= ZERO_FEEDBACK_MS)
        reading.zero = ZeroState::Idle;

    if (reading.state == SensorState::WarmingUp && now - lastAttempt < SENSOR_SETTLE_MS)
        return false;
    if (now - lastSample < SAMPLE_INTERVAL_MS) return false;
    lastSample = now;

    const uint16_t value = mpr.filteredData(0);
    // Saturation or a failed BusIO read (0xFFFF).
    if (value == 0 || value >= 1023) return sensorFault(reading);

    // Do not publish a live height until the initial zero decision is made.
    if (reading.zero != ZeroState::Sampling) updateLiveReading(reading, value);
    addSample(value);
    if (batch.count < SAMPLE_COUNT) return false;

    // Detect a module reset even when the data register returns plausible values.
    if (!registersValid()) return sensorFault(reading);

    const float mean = float(batch.sum) / batch.count;
    if (reading.zero == ZeroState::Sampling) finishZero(reading, mean);
    averageCm = calibratedHeight(mean, reading.dryCounts);
    batch = SampleBatch{};
    return true;
}
