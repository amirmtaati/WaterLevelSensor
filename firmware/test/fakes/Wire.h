#pragma once

#include <cassert>

namespace fake {
    extern bool busReady;
}

struct FakeWire {
    bool begin(int sda, int scl) {
        assert(sda == 22 && scl == 23);
        return fake::busReady;
    }
    void setTimeOut(unsigned ms) { assert(ms == 25); }
};
extern FakeWire Wire;
