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
static bool editingMax = false;
static bool redraw = false;
static unsigned draftMaxCm = DEFAULT_MAX_HEIGHT_CM;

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

static void drawRightText(int y, const char *text) {
    display.setTextSize(1);
    display.setCursor(OLED_WIDTH - 6 * strlen(text), y);
    display.print(text);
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

static void drawHeader(const char *title, Status status) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(title);
    drawRightText(0, label(status));
}

static void drawLevel(const Measurement &reading, unsigned maxHeightCm) {
    char value[12];
    display.setTextSize(3);
    display.setCursor(1, 16);

    if (showCounts) {
        snprintf(value, sizeof(value), "%7.2f", reading.counts);
        display.print(value);
        return;
    }

    // Display the actual ratio, including readings above 100%.
    const unsigned percent = lroundf(100 * reading.cm / maxHeightCm);
    snprintf(value, sizeof(value), "%3u%%", percent);
    display.print(value);

    // Keep the measured height and the selected maximum visible.
    snprintf(value, sizeof(value), "%4.1fcm", reading.cm);
    drawRightText(17, value);
    snprintf(value, sizeof(value), "MAX %ucm", maxHeightCm);
    drawRightText(29, value);
}

static void drawBar(float cm, unsigned maxHeightCm) {
    constexpr int width = OLED_WIDTH - 4;
    const int fill = lroundf(width * fminf(cm / maxHeightCm, 1.0f));
    display.drawRect(0, 42, OLED_WIDTH, 8, SSD1306_WHITE);
    if (fill > 0) display.fillRect(2, 44, fill, 4, SSD1306_WHITE);

    const int mark = 2 + lroundf(width * HIGH_LEVEL_RATIO);
    display.fillRect(mark - 1, 40, 3, 2, SSD1306_WHITE);
}

static const char *footer(const Measurement &reading, Status status) {
    if (reading.zero == ZeroState::Saved) return "Startup zero ready";
    if (reading.zero == ZeroState::Rejected) return "Zero skipped: check";
    if (reading.cm > fullCm) return "ABOVE RANGE: ESTIMATE";
    if (status == Status::High) return "HIGH WATER - CHECK";
    return showCounts ? "Tap:level Hold:max" : "Tap:raw Hold:max";
}

static void drawSettings(Status status) {
    drawHeader("MAX HEIGHT", status);
    char value[12];
    snprintf(value, sizeof(value), "%2u", draftMaxCm);
    display.setTextSize(3);
    display.setCursor(18, 16);
    display.print(value);
    display.setTextSize(2);
    display.setCursor(58, 23);
    display.print("cm");
    display.setTextSize(1);
    display.setCursor(0, 42);
    snprintf(value, sizeof(value), "%u-%ucm", MIN_MAX_HEIGHT_CM, MAX_MAX_HEIGHT_CM);
    display.print(value);
    display.setCursor(0, 56);
    display.print("Tap +1cm / Hold save");
}

static void drawScreen(const Measurement &reading, Status status, unsigned maxHeightCm) {
    display.clearDisplay();

    if (editingMax) {
        drawSettings(status);
    } else {
        drawHeader(showCounts ? "ELE0" : "LEVEL", status);
        if (reading.state == SensorState::Ready) {
            drawLevel(reading, maxHeightCm);
            drawBar(reading.cm, maxHeightCm);
            display.setTextSize(1);
            display.setCursor(0, 56);
            display.print(footer(reading, status));
        } else {
            display.setCursor(0, 22);
            if (status == Status::Fault) {
                display.println("Check MPR121 / probe");
                display.println("Retrying...");
            } else if (status == Status::Zeroing) {
                display.println("Keep probe dry");
                display.println("Measuring zero...");
            } else {
                display.print("Measuring...");
            }
        }
    }

    flushChanges();
}

void uiInit() {
    oledReady = display.begin(SSD1306_SWITCHCAPVCC);
    if (!oledReady) return;
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    drawScreen(Measurement{}, Status::Starting, DEFAULT_MAX_HEIGHT_CM);
}

void uiInput(ButtonEvent event, unsigned &maxHeightCm) {
    if (!oledReady || event == ButtonEvent::None) return;

    if (event == ButtonEvent::Hold) {
        if (editingMax) {
            maxHeightCm = draftMaxCm;
            showCounts = false;
        } else {
            draftMaxCm = maxHeightCm;
        }
        editingMax = !editingMax;
    } else if (editingMax) {
        draftMaxCm = draftMaxCm == MAX_MAX_HEIGHT_CM ? MIN_MAX_HEIGHT_CM : draftMaxCm + 1;
    } else {
        showCounts = !showCounts;
    }

    redraw = true;
}

void uiUpdate(const Measurement &reading, Status status, unsigned maxHeightCm) {
    static uint32_t lastFrame = 0;
    static Status lastStatus = Status::Starting;
    if (!oledReady) return;

    const uint32_t now = millis();
    const bool due = !editingMax && reading.state == SensorState::Ready &&
                     now - lastFrame >= OLED_FRAME_MS;
    if (!redraw && !due && status == lastStatus) return;

    drawScreen(reading, status, maxHeightCm);
    redraw = false;
    lastFrame = now;
    lastStatus = status;
}
