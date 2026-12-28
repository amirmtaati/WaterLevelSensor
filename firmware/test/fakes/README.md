# Host-side hardware doubles

[Regression tests](../README.md)

These lightweight headers implement only the parts of the Arduino and
Adafruit APIs that the current firmware calls:

| Header | Simulation |
| --- | --- |
| [Arduino.h](Arduino.h) | Time, GPIO, serial and basic Arduino primitives |
| [Wire.h](Wire.h) | I2C initialization and timeout interface |
| [Adafruit_MPR121.h](Adafruit_MPR121.h) | Sensor presence, counts and register configuration |
| [Adafruit_GFX.h](Adafruit_GFX.h) | Minimal drawing dependency |
| [Adafruit_SSD1306.h](Adafruit_SSD1306.h) | Display initialization, framebuffer and drawing |

The fake state and test harness in [firmware.cpp](../firmware.cpp) reconstruct
page transfers and count output transitions. The fakes are on the include
path only for the host tests. They must not be used as production drivers.

When adding a new hardware API usage, extend only the fake behavior needed
for the relevant test and compile with the actual ESP32 libraries too.
The simulation is deterministic and intentionally incomplete; it cannot
predict electrical noise, timing under real peripheral load or actual
display quality.
