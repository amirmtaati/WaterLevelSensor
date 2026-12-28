#include <Arduino.h>
#include <cstring>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "calibration.hh"
#include "config.hh"
#include "ui.hh"

// Use the same software SPI wiring as the working OLED smoke test.
static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, OLED_MOSI, OLED_CLK,
                                OLED_DC, OLED_RST, OLED_CS);

static bool oledReady = false;
static bool showCounts = false;

static void sendPage(uint8_t page, uint8_t left, uint8_t right, const uint8_t *data) {
    const uint8_t window[] = {SSD1306_COLUMNADDR, left, right,
                              SSD1306_PAGEADDR, page, page};
    digitalWrite(OLED_DC, LOW);
    digitalWrite(OLED_CS, LOW);
    for (uint8_t cmd : window) shiftOut(OLED_MOSI, OLED_CLK, MSBFIRST, cmd);
    digitalWrite(OLED_DC, HIGH);
    for (int x = left; x <= right; ++x) shiftOut(OLED_MOSI, OLED_CLK, MSBFIRST, data[x]);
    digitalWrite(OLED_CS, HIGH);
}

// SSD1306 memory is arranged in eight-pixel-high rows called pages.
static void refreshOled() {
    static uint8_t sent[OLED_WIDTH * OLED_HEIGHT / 8];
    static bool firstFrame = true;
    const uint8_t *frame = display.getBuffer();

    if (firstFrame) {
        display.display();
        memcpy(sent, frame, sizeof(sent));
        firstFrame = false;
        return;
    }

    // Keep the library's horizontal addressing mode and software SPI pins.
    for (uint8_t page = 0; page < OLED_HEIGHT / 8; ++page) {
        const int offset = page * OLED_WIDTH;
        uint8_t left = 0, right = OLED_WIDTH - 1;
        while (left < OLED_WIDTH && frame[offset + left] == sent[offset + left]) ++left;
        if (left == OLED_WIDTH) continue;
        while (right > left && frame[offset + right] == sent[offset + right]) --right;

        sendPage(page, left, right, frame + offset);
        memcpy(sent + offset + left, frame + offset + left, right - left + 1);
    }
}

static void drawValue(const Measurement &reading) {
    char value[8];
    display.setTextSize(3);
    if (showCounts) {
        snprintf(value, sizeof(value), "%7.2f", reading.counts);
        display.setCursor(1, 16);
        display.print(value);
    } else {
        snprintf(value, sizeof(value), "%4.1f", reading.cm);
        display.setCursor(10, 16);
        display.print(value);
        display.setTextSize(2);
        display.setCursor(90, 23);
        display.print("cm");
    }
}

static void drawBar(float cm) {
    constexpr float fullCm = levelStepCm * lastPoint;
    constexpr int width = OLED_WIDTH - 4;
    const int fill = lroundf(width * fminf(cm / fullCm, 1.0f));
    display.drawRect(0, 41, OLED_WIDTH, 9, SSD1306_WHITE);
    if (fill > 0) display.fillRect(2, 43, fill, 5, SSD1306_WHITE);
}

static const char *footer(float counts) {
    if (counts < levelCounts[lastPoint]) return "Above range: estimate";
    if (counts > levelCounts[0]) return "Above empty count";
    return showCounts ? "Tap for height" : "Tap for ELE0 counts";
}

static void drawScreen(const Measurement &reading) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(showCounts ? "MPR121 / ELE0" : "WATER LEVEL");
    display.setCursor(0, 22);

    if (reading.state == SensorState::Fault) {
        display.println("Check MPR121 / probe");
        display.println("Retrying...");
    } else if (reading.state == SensorState::WarmingUp) {
        display.print("Measuring...");
    } else {
        drawValue(reading);
        drawBar(reading.cm);
        display.setTextSize(1);
        display.setCursor(0, 56);
        display.print(footer(reading.counts));
    }
    refreshOled();
}

void uiInit() {
    oledReady = display.begin(SSD1306_SWITCHCAPVCC);
    if (!oledReady) return;

    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    drawScreen(Measurement{});
}

void uiUpdate(const Measurement &reading, bool clicked) {
    static unsigned long lastFrame = 0;
    static SensorState lastState = SensorState::WarmingUp;
    if (!oledReady) return;

    const unsigned long now = millis();
    const bool due = reading.state == SensorState::Ready && now - lastFrame >= OLED_FRAME_MS;
    if (!clicked && !due && reading.state == lastState) return;

    if (clicked) showCounts = !showCounts;
    drawScreen(reading);
    lastFrame = now;
    lastState = reading.state;
}
