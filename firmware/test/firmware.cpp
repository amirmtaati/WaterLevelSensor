#include <cmath>
#include <iostream>
#include <limits>

#include "Arduino.h"
#include "Wire.h"
#include "Adafruit_MPR121.h"
#include "Adafruit_SSD1306.h"
#include "calibration.hh"

FakeSerial Serial;
FakeWire Wire;

namespace fake {
    // Start near the 32-bit millis() rollover.
    uint32_t now = std::numeric_limits<uint32_t>::max() - 1500;
    int pins[40]{}, modes[40]{};
    unsigned beeps = 0, attempts = 0, samples = 0;
    bool busReady = true, sensorPresent = true, screenPresent = true;
    uint16_t counts = 588;
    uint8_t registers[256]{};
    std::array<uint8_t, 1024> frame{}, panel{};
    std::string text;
    unsigned fullFrames = 0, dataBytes = 0;
}

void setup();
void loop();

// Decode each SSD1306 window and write its bytes into simulated panel memory.
void shiftOut(int data, int clock, int order, uint8_t value) {
    using namespace fake;
    static uint8_t command[6];
    static unsigned index = 0, col = 0;
    assert(screenPresent && data == 21 && clock == 13 && order == MSBFIRST);
    assert(pins[32] == LOW);
    if (pins[18] == LOW) {
        assert(index < 6);
        command[index++] = value;
        if (index == 6) {
            assert(command[0] == 0x21 && command[3] == 0x22);
            assert(command[1] <= command[2] && command[2] < 128);
            assert(command[4] == command[5] && command[4] < 8);
            col = command[1];
        }
    } else {
        assert(index == 6 && col <= command[2]);
        panel[128 * command[4] + col++] = value;
        ++dataBytes;
        if (col > command[2]) index = 0;
    }
}

static void run(unsigned ms) {
    while (ms--) {
        ++fake::now;
        loop();
        if (fake::screenPresent) {
            assert(fake::pins[32] == HIGH);
            assert(fake::panel == fake::frame);
        }
    }
}

static void button(bool down) { fake::pins[34] = down ? LOW : HIGH; }

static void tap() {
    button(true); run(5);
    button(false); run(5);
    button(true); run(100);
    button(false); run(100);
}

static void hold() {
    button(true); run(2150);
    button(false); run(1100);
}

static void expectText(const char *expected) {
    if (fake::screenPresent) assert(fake::text.find(expected) != std::string::npos);
}

static void expectHeight(float expected, float tolerance = 0.05f) {
    assert(!Serial.values.empty());
    if (std::fabs(Serial.values.back() - expected) >= tolerance) std::cerr << "at " << fake::now << " expected " << expected << " actual " << Serial.values.back() << "\n";
    assert(std::fabs(Serial.values.back() - expected) < tolerance);
}

int main(int argc, char **argv) {
    using namespace fake;
    screenPresent = argc < 2 || std::string(argv[1]) != "no-screen";

    if (argc > 1 && std::string(argv[1]) == "bus-fault") {
        busReady = false;
        button(false);
        setup();
        run(1200);
        expectText("FAULT");
        assert(Serial.values.empty() && attempts == 0);
        busReady = true;
        run(3600);
        expectHeight(0);
        std::cout << "Startup bus recovery passed\n";
        return 0;
    }

    if (argc > 1 && (std::string(argv[1]) == "wet-boot" ||
                     std::string(argv[1]) == "unstable-boot")) {
        const bool wet = std::string(argv[1]) == "wet-boot";
        counts = wet ? 410 : 588;
        button(false);
        setup();
        run(1450);
        assert(Serial.values.empty());
        if (!wet) counts = 610; // Reject an unstable startup batch.
        run(1150);
        expectText("Zero skipped");
        counts = 570;
        run(2400);
        // Even a stable value within the dry range cannot trigger late zero.
        expectHeight(calibratedHeight(570, 0));
        counts = 576;
        run(2300);
        expectHeight(0);
        std::cout << "Unsafe startup zero rejected\n";
        return 0;
    }

    // Zero once automatically. A button held at power-up cannot open settings.
    button(true);
    setup();
    run(1400);
    expectText("ZEROING");
    assert(Serial.values.empty());
    run(1200);
    expectHeight(0);
    expectText("Startup zero ready");
    assert(pins[26] && !pins[25] && !pins[27]);
    button(false); run(100);
    expectText("LEVEL");

    tap(); expectText("ELE0");
    tap(); expectText("LEVEL");

    run(2500); // Let zeroing feedback expire.
    const unsigned idleBytes = dataBytes;
    run(1000);
    assert(dataBytes == idleBytes);

    counts = 410; run(2300);
    expectHeight(5, 0.1f);
    expectText(" 25%");
    expectText("NORMAL");
    assert(pins[27] && !pins[25]);

    if (screenPresent) {
        hold(); expectText("MAX HEIGHT");
        for (int i = 0; i < 5; ++i) tap();
        expectText("25cm");

        // Unsaved settings cannot change the active threshold or percentage.
        counts = 190; run(2400);
        expectHeight(20);
        expectText("CRITICAL");
        expectText("Tap to mute first");
        tap();
        expectText("CRIT MUTE");
        expectText("25cm"); // The first tap acknowledges, without incrementing.
        const unsigned silenced = beeps;
        run(3000);
        assert(beeps == silenced);

        hold(); expectText("CRIT HEIGHT");
        expectText("18cm");
        for (int i = 0; i < 4; ++i) tap();
        expectText("22cm");
        hold();
        expectText(" 80%");
        expectText("MAX 25cm");
        expectText("NORMAL");

        // Restore 20 cm. The critical height is clamped to the new maximum,
        // then selected independently by wrapping from 20 to 1.
        hold();
        for (int i = 0; i < 16; ++i) tap();
        expectText(" 5cm");
        for (int i = 0; i < 15; ++i) tap();
        expectText("20cm");
        hold();
        expectText("CRIT HEIGHT");
        expectText("20cm");
        for (int i = 0; i < 18; ++i) tap();
        expectText("18cm");
        hold();
        expectText("100%");
        expectText("MAX 20cm");
        expectText("CRITICAL");
    } else {
        counts = 190; run(2400);
        expectHeight(20);
    }

    // Sound repeats and the red LED alternates while a critical alarm is active.
    const unsigned beforeRepeat = beeps;
    bool redOn = false, redOff = false;
    for (unsigned i = 0; i < 3100; ++i) {
        run(1);
        redOn |= pins[25] == HIGH;
        redOff |= pins[25] == LOW;
    }
    assert(beeps > beforeRepeat && redOn && redOff);
    tap();
    expectText("CRIT MUTE");
    const unsigned mutedBeeps = beeps;
    assert(pins[19] == LOW);
    redOn = redOff = false;
    for (unsigned i = 0; i < 5200; ++i) {
        run(1);
        redOn |= pins[25] == HIGH;
        redOff |= pins[25] == LOW;
        assert(pins[19] == LOW);
    }
    assert(beeps == mutedBeeps && redOn && redOff);

    counts = 209; run(2200);
    expectText("CRIT MUTE");
    assert(beeps == mutedBeeps); // Hysteresis holds the acknowledged alarm.
    counts = 220; run(2200);
    expectText("NORMAL");
    counts = 190; run(2400);
    assert(beeps > mutedBeeps); // A new critical episode re-arms the buzzer.
    expectText("CRITICAL");
    counts = 180; run(2200);
    expectText("EST.");
    expectText("106%");
    tap(); expectText("ESTIMATE");

    // A different alarm must sound even when the previous one was muted.
    const unsigned mutedCritical = beeps;
    sensorPresent = false; run(900);
    expectText("FAULT");
    assert(beeps > mutedCritical);
    tap(); expectText("FAULT MUTE");
    const unsigned mutedDuringFault = beeps;
    sensorPresent = true; run(4300);
    expectText("CRITICAL");
    assert(beeps > mutedDuringFault);
    tap(); expectText("CRIT MUTE");

    // Reproduce full immersion followed by a wet, fully withdrawn probe.
    counts = 576; run(2300);
    expectHeight(0);
    expectText("  0%");
    expectText("0.0cm");
    expectText("EMPTY");
    assert(pins[26] && !pins[25] && !pins[27] && !pins[19]);

    // No restart or late zero required; refilling restores the original 5 cm knot.
    counts = 410; run(2300);
    expectHeight(5, 0.1f);
    counts = 576; run(2300);
    expectHeight(0);
    expectText("EMPTY");
    const unsigned beforeFault = beeps;

    // A sensor reset can produce plausible counts but invalid configuration.
    counts = 570; // A different shallow-water reading must not become the new zero.
    registers[MPR121_ECR] = 0;
    run(1200);
    expectText("FAULT");
    const auto stopped = Serial.values.size();
    run(500);
    assert(Serial.values.size() == stopped && beeps > beforeFault);
    tap(); expectText("FAULT MUTE");
    const unsigned mutedFault = beeps;
    assert(pins[19] == LOW);
    run(3400);
    expectHeight(calibratedHeight(570, 588));
    assert(registers[MPR121_ECR] == 0x81 && beeps == mutedFault);

    counts = 588;
    sensorPresent = false; run(1200);
    expectText("FAULT");
    const auto disconnected = Serial.values.size();
    run(2200);
    assert(Serial.values.size() == disconnected && beeps > mutedFault);
    tap(); expectText("FAULT MUTE");
    const unsigned secondFault = beeps;
    sensorPresent = true; run(4300);
    expectHeight(0);
    assert(attempts >= 3);

    counts = 1023; run(700);
    expectText("FAULT");
    assert(beeps > secondFault);
    tap(); expectText("FAULT MUTE");
    assert(pins[19] == LOW);
    assert(fullFrames == (screenPresent ? 1U : 0U));

    std::cout << "Firmware regression tests passed (OLED "
              << (screenPresent ? "enabled" : "unavailable") << ")\n";
}
