#include <Arduino.h>
#include <cstring>
#include <cmath>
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
static void flushChanges() {
    static uint8_t sent[OLED_WIDTH * OLED_HEIGHT / 8]; // Last transmitted frame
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
    constexpr int width = OLED_WIDTH - 4;
    const int fill = lroundf(width * fminf(cm / fullCm, 1.0f));
    display.drawRect(0, 42, OLED_WIDTH, 8, SSD1306_WHITE);
    if (fill > 0) display.fillRect(2, 44, fill, 4, SSD1306_WHITE);
    // Marker above the bar shows the high-level threshold.
    const int mark = 2 + lroundf(width * fminf(HIGH_LEVEL_CM / fullCm, 1.0f));
    display.fillRect(mark - 1, 40, 3, 2, SSD1306_WHITE);
}

static const char *label(Status status) {
    switch (status) {
        case Status::Starting: return "STARTING";
        case Status::Zeroing:  return "ZEROING";
        case Status::Empty:    return "EMPTY";
        case Status::Low:      return "LOW";
        case Status::Normal:   return "NORMAL";
        case Status::High:     return "HIGH !";
        case Status::Fault:    return "FAULT";
    }
    return "";
}

static const char *footer(const Measurement &reading, Status status) {
    if (reading.cm > fullCm) return "ABOVE RANGE: ESTIMATE";
    if (status == Status::High) return "HIGH WATER - CHECK";
    if (reading.zero == ZeroState::Sampling) return "Keep probe still";
    if (reading.zero == ZeroState::Saved) return "Zero set for session";
    if (reading.zero == ZeroState::Rejected) return "Retry dry and still";
    if (showCounts) return "Tap for height";
    if (reading.dryCounts == 0 && reading.counts >= minDryCounts &&
        reading.counts <= maxDryCounts) return "Dry? Hold 2s to zero";
    return "Tap for ELE0 counts";
}

static void drawHeader(Status status) {
    display.setTextSize(1);
    display.setCursor(0, 1);
    display.print(showCounts ? "ELE0" : "LEVEL");
    display.setCursor(37, 1);
    display.print(label(status));
}

static void drawPercentage(float cm) {
    char percent[6];
    if (cm > fullCm)
        snprintf(percent, sizeof(percent), ">100%%");
    else
        snprintf(percent, sizeof(percent), "%4d%%", int(lroundf(100 * cm / fullCm)));
    display.setCursor(98, 1);
    display.print(percent);
}

static void drawScreen(const Measurement &reading, Status status) {
    display.clearDisplay();
    drawHeader(status);

    if (reading.state == SensorState::Ready) {
        drawPercentage(reading.cm);
        drawValue(reading);
        drawBar(reading.cm);
        display.setTextSize(1);
        display.setCursor(0, 56);
        display.print(footer(reading, status));
    } else {
        display.setCursor(0, 22);
        if (status == Status::Fault) {
            display.println("Check MPR121 / probe");
            display.println("Retrying...");
        } else {
            display.print("Measuring...");
        }
    }
    flushChanges();
}

void uiInit() {
    oledReady = display.begin(SSD1306_SWITCHCAPVCC);
    if (!oledReady) return;
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    drawScreen(Measurement{}, Status::Starting);
}

void uiUpdate(const Measurement &reading, Status status, bool clicked) {
    static uint32_t lastFrame = 0;
    static Status lastStatus = Status::Starting;
    if (!oledReady) return;
    const uint32_t now = millis();
    const bool due = reading.state == SensorState::Ready && now - lastFrame >= OLED_FRAME_MS;
    if (!clicked && !due && status == lastStatus) return;
    if (clicked) showCounts = !showCounts;
    drawScreen(reading, status);
    lastFrame = now;
    lastStatus = status;
}
