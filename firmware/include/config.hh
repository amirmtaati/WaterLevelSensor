#pragma once

// MPR121 (I2C)
#define SDA_PIN 22
#define SCL_PIN 23
#define MPR_ADDR 0x5A
#define MPR_CONFIG1 0x14  // 20 uA
#define MPR_CONFIG2 0x62  // 2 us charge, 4 ms electrode interval

// SSD1306 (software SPI)
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_CLK 13
#define OLED_MOSI 21
#define OLED_RST 14
#define OLED_DC 18
#define OLED_CS 32
#define OLED_FRAME_MS 40UL

// Button and outputs
#define BUTTON_PIN 34     // External pull-up, active low
#define RED_LED_PIN 25
#define GREEN_LED_PIN 27
#define BLUE_LED_PIN 26
#define BUZZER_PIN 19
#define BUZZER_ENABLED 1  // Active buzzer with a transistor driver

#define DEBOUNCE_MS 50UL
#define BUTTON_HOLD_MS 2000UL

// User-selectable reference height, kept in RAM.
#define DEFAULT_MAX_HEIGHT_CM 20U
#define MIN_MAX_HEIGHT_CM 5U
#define MAX_MAX_HEIGHT_CM 40U
#define DEFAULT_CRITICAL_HEIGHT_CM 18U
#define MIN_CRITICAL_HEIGHT_CM 1U
#define CRITICAL_HYSTERESIS_CM 0.5f
#define ALARM_REPEAT_MS 2500UL
#define LOW_LEVEL_RATIO 0.125f
#define LOW_HYSTERESIS_RATIO 0.025f

// Measurement and recovery
#define SAMPLE_INTERVAL_MS 20UL
#define SAMPLE_COUNT 50U
#define SENSOR_SETTLE_MS 1000UL
#define SENSOR_RETRY_MS 2000UL
#define SENSOR_TIMEOUT_MS 25U
#define LIVE_SMOOTHING 0.2f
#define ZERO_MAX_SPREAD 8U
#define ZERO_FEEDBACK_MS 1800UL

static_assert(SAMPLE_COUNT > 0 && SAMPLE_INTERVAL_MS > 0, "Invalid sampling settings");
static_assert(LIVE_SMOOTHING > 0 && LIVE_SMOOTHING <= 1, "Invalid filter coefficient");
static_assert(MIN_MAX_HEIGHT_CM > 0 && MIN_MAX_HEIGHT_CM <= DEFAULT_MAX_HEIGHT_CM &&
              DEFAULT_MAX_HEIGHT_CM <= MAX_MAX_HEIGHT_CM, "Invalid maximum height range");
static_assert(MIN_CRITICAL_HEIGHT_CM > 0 && MIN_CRITICAL_HEIGHT_CM <= MIN_MAX_HEIGHT_CM &&
              DEFAULT_CRITICAL_HEIGHT_CM >= MIN_CRITICAL_HEIGHT_CM &&
              DEFAULT_CRITICAL_HEIGHT_CM <= DEFAULT_MAX_HEIGHT_CM, "Invalid critical height");
static_assert(CRITICAL_HYSTERESIS_CM >= 0 && CRITICAL_HYSTERESIS_CM < MIN_CRITICAL_HEIGHT_CM,
              "Invalid critical hysteresis");
static_assert(LOW_LEVEL_RATIO >= 0 && LOW_LEVEL_RATIO < 1 &&
              LOW_HYSTERESIS_RATIO >= 0 && LOW_LEVEL_RATIO + LOW_HYSTERESIS_RATIO < 1,
              "Invalid low warning settings");
