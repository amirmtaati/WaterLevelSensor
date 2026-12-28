#pragma once

#include <algorithm>
#include <array>
#include <string>

#include "Arduino.h"

#define SSD1306_WHITE 1
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_COLUMNADDR 0x21
#define SSD1306_PAGEADDR 0x22

namespace fake {
    extern bool screenPresent;
    extern std::array<uint8_t, 1024> frame, panel;
    extern std::string text;
    extern unsigned fullFrames, dataBytes;
}

// Minimal drawing double. Glyphs use synthetic pixels to test layout and
// partial buffer transfers without copying the display library's font.
class Adafruit_SSD1306 {
    int x = 0, y = 0, size = 1;

    void pixel(int col, int row) {
        assert(col >= 0 && col < 128 && row >= 0 && row < 64);
        fake::frame[col + 128 * (row / 8)] |= 1U << (row % 8);
    }

public:
    Adafruit_SSD1306(int w, int h, int mosi, int clk, int dc, int rst, int cs) {
        assert(w == 128 && h == 64 && mosi == 21 && clk == 13);
        assert(dc == 18 && rst == 14 && cs == 32);
    }

    bool begin(int mode) {
        assert(mode == SSD1306_SWITCHCAPVCC);
        pinMode(18, OUTPUT);
        pinMode(32, OUTPUT);
        digitalWrite(32, HIGH);
        return fake::screenPresent;
    }

    void clearDisplay() { fake::frame.fill(0); fake::text.clear(); }
    void setTextColor(int) {}
    void setTextWrap(bool) {}
    void setTextSize(int n) { size = n; }
    void setCursor(int col, int row) { x = col; y = row; }

    void print(const char *s) {
        fake::text += s;
        for (; *s; ++s) {
            assert(x + 6 * size <= 128 && y + 8 * size <= 64);
            for (int c = 0; c < 5 * size; ++c)
                for (int r = 0; r < 7 * size; ++r)
                    if (*s != ' ' && ((unsigned(*s) >> ((c / size + r / size) % 7)) & 1))
                        pixel(x + c, y + r);
            x += 6 * size;
        }
    }

    void println(const char *s) { print(s); x = 0; y += 8 * size; }

    void drawRect(int a, int b, int w, int h, int) {
        for (int n = 0; n < w; ++n) {
            pixel(a + n, b);
            pixel(a + n, b + h - 1);
        }
        for (int n = 0; n < h; ++n) {
            pixel(a, b + n);
            pixel(a + w - 1, b + n);
        }
    }

    void fillRect(int a, int b, int w, int h, int) {
        for (int n = 0; n < w; ++n)
            for (int m = 0; m < h; ++m)
                pixel(a + n, b + m);
    }

    uint8_t *getBuffer() { return fake::frame.data(); }
    void display() {
        assert(fake::screenPresent);
        fake::panel = fake::frame;
        ++fake::fullFrames;
        fake::dataBytes += 1024;
    }
};
