#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "calibration.hh"
#include "config.hh"
#include "sensor.hh"
#include "utils.hh"

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &SPI, OLED_DC, OLED_RST,
                         OLED_CS, 8000000UL);

Measurement reading;
bool oledReady = false;
bool showCounts = false;

void drawScreen() {
    if (!oledReady) return;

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
        display.setTextSize(3);
        if (showCounts) {
            display.setCursor(1, 14);
            display.print(reading.counts, 2);
        } else {
            // Reserve four characters so the decimal point stays in place.
            char value[8];
            snprintf(value, sizeof(value), "%4.1f", reading.cm);
            display.setCursor(10, 14);
            display.print(value);
            display.setTextSize(2);
            display.setCursor(90, 21);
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
    display.display();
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
    SPI.begin(OLED_CLK, -1, OLED_MOSI, -1);
    // Keep our SPI pins when the display library initializes the controller.
    oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0, true, false);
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
