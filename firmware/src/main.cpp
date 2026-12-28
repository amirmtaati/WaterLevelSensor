#include <Arduino.h>
#include <cstring>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "calibration.hh"
#include "config.hh"
#include "sensor.hh"
#include "utils.hh"

// Use the same software SPI wiring as the working OLED smoke test.
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, OLED_MOSI, OLED_CLK,
                         OLED_DC, OLED_RST, OLED_CS);

Measurement reading;
bool oledReady = false;
bool showCounts = false;

// SSD1306 memory is arranged in eight-pixel-high rows called pages.
void refreshOled() {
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
        while (frame[offset + right] == sent[offset + right]) --right;

        const uint8_t window[] = {SSD1306_COLUMNADDR, left, right,
                                  SSD1306_PAGEADDR, page, page};
        digitalWrite(OLED_DC, LOW);
        digitalWrite(OLED_CS, LOW);
        for (uint8_t cmd : window) shiftOut(OLED_MOSI, OLED_CLK, MSBFIRST, cmd);
        digitalWrite(OLED_DC, HIGH);
        for (int x = left; x <= right; ++x) {
            shiftOut(OLED_MOSI, OLED_CLK, MSBFIRST, frame[offset + x]);
            sent[offset + x] = frame[offset + x];
        }
        digitalWrite(OLED_CS, HIGH);
    }
}

void drawScreen() {
    if (!oledReady) return;

    display.clearDisplay(); // Only clears the off-screen buffer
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
        display.setTextSize(3);
        char value[8];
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

        const float fullCm = 2.5f * lastPoint;
        int fill = lroundf(124 * fminf(reading.cm / fullCm, 1.0f));
        display.drawRect(0, 41, 128, 9, SSD1306_WHITE);
        if (fill > 0) display.fillRect(2, 43, fill, 5, SSD1306_WHITE);

        display.setTextSize(1);
        display.setCursor(0, 56);
        if (reading.counts < levelCounts[lastPoint])
            display.print("Above range: estimate");
        else if (reading.counts > levelCounts[0])
            display.print("Above empty count");
        else
            display.print(showCounts ? "Tap for height" : "Tap for ELE0 counts");
    }
    refreshOled();
}

void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT); // GPIO34 uses the external pull-up
    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(BLUE_LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    sensorInit();
    oledReady = display.begin(SSD1306_SWITCHCAPVCC);
    if (oledReady) {
        display.setTextColor(SSD1306_WHITE);
        display.setTextWrap(false);
        drawScreen();
    }
}

void loop() {
    static unsigned long lastFrame = 0;
    bool clicked = buttonClicked(BUTTON_PIN);
    if (clicked) showCounts = !showCounts;

    SensorState previous = reading.state;
    float serialCm;
    if (sensorUpdate(reading, serialCm)) Serial.println(serialCm, 2);

    bool changed = previous != reading.state;
    if (changed) {
        digitalWrite(RED_LED_PIN, reading.state == SensorState::Fault);
        digitalWrite(GREEN_LED_PIN, reading.state == SensorState::Ready);
    }

    unsigned long now = millis();
    bool frameDue = reading.state == SensorState::Ready && now - lastFrame >= OLED_FRAME_MS;
    if (clicked || changed || frameDue) {
        lastFrame = now;
        drawScreen();
    }
}
