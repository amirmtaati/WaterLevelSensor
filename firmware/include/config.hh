#ifndef CONFIG_HH
#define CONFIG_HH

#define SDA_PIN  22
#define SCL_PIN  23

#define RED_LED_PIN 25
#define GREEN_LED_PIN 27
#define BLUE_LED_PIN 26

#define BUTTON_PIN 34
#define DEBOUNCE_MS 50

#define BUZZER_PIN 19

#define OLED_WIDTH  128
#define OLED_HEIGHT 64

#define OLED_CLK  13
#define OLED_MOSI 21
#define OLED_RST  14
#define OLED_DC   18
#define OLED_CS   32
#define OLED_FRAME_MS 40UL  // Up to 25 frames per second

#define MPR_ADDR 0x5A
#define MPR_CONFIG1 0x14  // 20 uA
#define MPR_CONFIG2 0x62  // 2 us charge, 4 ms electrode interval
#define SAMPLE_INTERVAL_MS 20UL
#define SAMPLE_COUNT 50

#endif
