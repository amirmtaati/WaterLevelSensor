#pragma once

#include <cassert>
#include <cstdint>
#include <vector>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define MSBFIRST 1

namespace fake {
    extern uint32_t now;
    extern int pins[40];
    extern int modes[40];
    extern unsigned beeps;
}

inline uint32_t millis() { return fake::now; }
inline void pinMode(int pin, int mode) { fake::modes[pin] = mode; }
inline int digitalRead(int pin) { return fake::pins[pin]; }

inline void digitalWrite(int pin, int value) {
    assert(fake::modes[pin] == OUTPUT);
    if (pin == 19 && value && !fake::pins[pin]) ++fake::beeps;
    fake::pins[pin] = value;
}

void shiftOut(int data, int clock, int order, uint8_t value);

struct FakeSerial {
    std::vector<float> values;
    void begin(int baud) { assert(baud == 115200); }
    void println(float value, int digits) {
        assert(digits == 2);
        values.push_back(value);
    }
};
extern FakeSerial Serial;
