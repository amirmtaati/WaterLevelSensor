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
enum class View { Level, Counts, MaxHeight, CriticalHeight };
static View view = View::Level;
static Settings draft;
static bool redraw = false;

static bool editing() {
    return view == View::MaxHeight || view == View::CriticalHeight;
}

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

static const char *label(const OutputState &output) {
    switch (output.status) {
        case Status::Starting: return "STARTING";
        case Status::Zeroing:  return "ZEROING";
        case Status::Empty:    return "EMPTY";
        case Status::Low:      return "LOW";
        case Status::Normal:   return "NORMAL";
        case Status::Critical: return output.muted ? "CRIT MUTE" : "CRITICAL";
        case Status::Fault:    return output.muted ? "FAULT MUTE" : "FAULT";
    }
    return "";
}

static void drawHeader(const char *title, const OutputState &output) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(title);
    drawRightText(0, label(output));
}

static bool canMute(const OutputState &output) {
    return BUZZER_ENABLED && isAlarm(output.status) && !output.muted;
}

static void drawLevel(const Measurement &reading, const Settings &settings) {
    char value[12];
    display.setTextSize(3);
    display.setCursor(1, 16);

    if (view == View::Counts) {
        snprintf(value, sizeof(value), "%7.2f", reading.counts);
        display.print(value);
        return;
    }

    const unsigned percent = lroundf(100 * reading.cm / settings.maxHeightCm);
    snprintf(value, sizeof(value), "%3u%%", percent);
    display.print(value);

    snprintf(value, sizeof(value), "%4.1fcm", reading.cm);
    drawRightText(17, value);
    snprintf(value, sizeof(value), "MAX %ucm", settings.maxHeightCm);
    drawRightText(29, value);
}

static void drawBar(float cm, const Settings &settings) {
    constexpr int width = OLED_WIDTH - 4;
    const int fill = lroundf(width * fminf(cm / settings.maxHeightCm, 1.0f));
    display.drawRect(0, 42, OLED_WIDTH, 8, SSD1306_WHITE);
    if (fill > 0) display.fillRect(2, 44, fill, 4, SSD1306_WHITE);

    const int mark = 2 + lroundf(width * float(settings.criticalHeightCm) / settings.maxHeightCm);
    display.fillRect(mark - 1, 40, 3, 2, SSD1306_WHITE);
}

static void drawFooter(const Measurement &reading, const OutputState &output, const Settings &settings) {
    display.setTextSize(1);
    display.setCursor(0, 56);
    if (canMute(output)) {
        display.print(reading.cm > fullCm ? "EST. / Tap to mute" : "Tap to mute buzzer");
    } else if (reading.cm > fullCm) {
        display.print("ABOVE RANGE: ESTIMATE");
    } else if (output.muted) {
        display.print("Muted - still alarm");
    } else if (reading.zero == ZeroState::Saved) {
        display.print("Startup zero ready");
    } else if (reading.zero == ZeroState::Rejected) {
        display.print("Zero skipped: check");
    } else if (view == View::Counts) {
        display.print("Tap:level Hold:menu");
    } else {
        char value[24];
        snprintf(value, sizeof(value), "CRIT %ucm Hold:menu", settings.criticalHeightCm);
        display.print(value);
    }
}

static void drawSettings(const OutputState &output) {
    const bool critical = view == View::CriticalHeight;
    drawHeader(critical ? "CRIT HEIGHT" : "MAX HEIGHT", output);
    char value[12];
    snprintf(value, sizeof(value), "%2u", critical ? draft.criticalHeightCm : draft.maxHeightCm);
    display.setTextSize(3);
    display.setCursor(18, 16);
    display.print(value);
    display.setTextSize(2);
    display.setCursor(58, 23);
    display.print("cm");
    display.setTextSize(1);
    display.setCursor(0, 42);
    snprintf(value, sizeof(value), "%u-%ucm", critical ? MIN_CRITICAL_HEIGHT_CM : MIN_MAX_HEIGHT_CM,
             critical ? draft.maxHeightCm : MAX_MAX_HEIGHT_CM);
    display.print(value);
    display.setCursor(0, 56);
    if (canMute(output)) display.print("Tap to mute first");
    else display.print(critical ? "Tap +1cm / Hold save" : "Tap +1cm / Hold next");
}

static void drawScreen(const Measurement &reading, const OutputState &output, const Settings &settings) {
    display.clearDisplay();

    if (editing()) {
        drawSettings(output);
    } else {
        drawHeader(view == View::Counts ? "ELE0" : "LEVEL", output);
        if (reading.state == SensorState::Ready) {
            drawLevel(reading, settings);
            drawBar(reading.cm, settings);
            drawFooter(reading, output, settings);
        } else {
            display.setCursor(0, 22);
            if (output.status == Status::Fault) {
                display.println("Check MPR121 / probe");
                display.println("Retrying...");
                display.setCursor(0, 56);
                display.print(canMute(output) ? "Tap to mute buzzer" : output.muted ? "Alarm muted" : "Check wiring");
            } else if (output.status == Status::Zeroing) {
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
    drawScreen(Measurement{}, {Status::Starting, false, false}, Settings{});
}

static unsigned nextHeight(unsigned value, unsigned minimum, unsigned maximum) {
    return value >= maximum ? minimum : value + 1;
}

void uiInput(ButtonEvent event, Settings &settings) {
    if (!oledReady || event == ButtonEvent::None) return;

    if (event == ButtonEvent::Hold) {
        if (view == View::MaxHeight) {
            if (draft.criticalHeightCm > draft.maxHeightCm) draft.criticalHeightCm = draft.maxHeightCm;
            view = View::CriticalHeight;
        } else if (view == View::CriticalHeight) {
            settings = draft;
            view = View::Level;
        } else {
            draft = settings;
            view = View::MaxHeight;
        }
    } else if (view == View::MaxHeight) {
        draft.maxHeightCm = nextHeight(draft.maxHeightCm, MIN_MAX_HEIGHT_CM, MAX_MAX_HEIGHT_CM);
    } else if (view == View::CriticalHeight) {
        draft.criticalHeightCm = nextHeight(draft.criticalHeightCm, MIN_CRITICAL_HEIGHT_CM, draft.maxHeightCm);
    } else {
        view = view == View::Counts ? View::Level : View::Counts;
    }

    redraw = true;
}

void uiUpdate(const Measurement &reading, const OutputState &output, const Settings &settings) {
    static uint32_t lastFrame = 0;
    static Status lastStatus = Status::Starting;
    static bool lastMuted = false;
    if (!oledReady) return;

    const uint32_t now = millis();
    const bool due = !editing() && reading.state == SensorState::Ready &&
                     now - lastFrame >= OLED_FRAME_MS;
    if (!redraw && !due && output.status == lastStatus && output.muted == lastMuted) return;

    drawScreen(reading, output, settings);
    redraw = false;
    lastFrame = now;
    lastStatus = output.status;
    lastMuted = output.muted;
}
