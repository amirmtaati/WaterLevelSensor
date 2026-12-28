#pragma once

#include <cassert>
#include <cstdint>

#define MPR121_CONFIG1 0x5C
#define MPR121_CONFIG2 0x5D
#define MPR121_ECR 0x5E
#define MPR121_AUTOCONFIG0 0x7B

namespace fake {
    extern uint16_t counts;
    extern uint8_t registers[256];
    extern bool sensorPresent;
    extern unsigned attempts;
    extern unsigned samples;
}

struct Adafruit_MPR121 {
    bool begin(int address) {
        assert(address == 0x5A);
        ++fake::attempts;
        return fake::sensorPresent;
    }
    void writeRegister(uint8_t reg, uint8_t value) { fake::registers[reg] = value; }
    uint8_t readRegister8(uint8_t reg) {
        return fake::sensorPresent ? fake::registers[reg] : 0xFF;
    }
    uint16_t filteredData(int channel) {
        assert(channel == 0);
        ++fake::samples;
        return fake::sensorPresent ? fake::counts : 0xFFFF;
    }
};
