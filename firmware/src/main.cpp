#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "calibration.hh"
#include "config.hh"
#include "sensor.hh"
#include "utils.hh"

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, OLED_MOSI, OLED_CLK,
                         OLED_DC, OLED_RST, OLED_CS);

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
        display.setTextSize(2);
        if (showCounts) {
            display.print(reading.counts, 2);
        } else {
            display.print(reading.cm, 1);
            display.print(" cm");
        }
        display.setTextSize(1);
        display.setCursor(0, 52);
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
    oledReady = display.begin(SSD1306_SWITCHCAPVCC);
    if (oledReady) {
        display.setTextColor(SSD1306_WHITE);
        display.setTextWrap(false);
    }
}

void loop() {
    bool clicked = buttonClicked(BUTTON_PIN);
    if (clicked) showCounts = !showCounts;

    bool updated = sensorUpdate(reading);
    if (updated) {
        digitalWrite(RED_LED_PIN, reading.state == SensorState::Fault);
        digitalWrite(GREEN_LED_PIN, reading.state == SensorState::Ready);
        if (reading.state == SensorState::Ready) Serial.println(reading.cm, 2);
    }
    if (updated || clicked) drawScreen();
}
