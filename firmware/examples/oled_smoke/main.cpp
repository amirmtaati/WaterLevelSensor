#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.hh"
#include "utils.hh"

Adafruit_SSD1306 display(
    OLED_WIDTH,
    OLED_HEIGHT,
    OLED_MOSI,
    OLED_CLK,
    OLED_DC,
    OLED_RST,
    OLED_CS
);

void setup() {
   Serial.begin(115200);

   pinMode(RED_LED_PIN, OUTPUT);
   pinMode(GREEN_LED_PIN, OUTPUT);
   pinMode(BLUE_LED_PIN, OUTPUT);
   pinMode(BUZZER_PIN, OUTPUT);
   pinMode(BUTTON_PIN, INPUT);

    if (!display.begin(SSD1306_SWITCHCAPVCC)) {
        Serial.println("OLED initialization failed!");
        while (true) delay(100);
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(0, 0);

    display.println("Hello!");
    display.println("ESP32");

    display.display();
}

void loop() {

}