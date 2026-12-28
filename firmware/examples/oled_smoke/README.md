# OLED smoke test

[Examples](../README.md) · [Wiring](../../../docs/hardware.md)

[`main.cpp`](main.cpp) initializes a 128 × 64 SSD1306 over software SPI and
prints `Hello!` and `ESP32`. It does not run the normal sensor, settings
or warning logic. Use it to isolate display wiring/controller problems.

| OLED pin | GPIO |
| --- | ---: |
| D0 / CLK | 13 |
| D1 / MOSI | 21 |
| RES | 14 |
| DC | 18 |
| CS | 32 |

Connect compatible VCC and GND. See config.hh for the current assignments.

## Build in an isolated PlatformIO project

From the firmware directory, create a temporary copy of the required files:

```sh
smoke=$(mktemp -d)
mkdir -p "$smoke/src" "$smoke/include"
cp platformio.ini "$smoke/"
cp include/config.hh "$smoke/include/"
cp examples/oled_smoke/main.cpp "$smoke/src/"
pio run -d "$smoke"
pio run -d "$smoke" -t upload
pio device monitor -d "$smoke" -b 115200
```

This leaves the production source untouched. Stop the monitor when done;
remove the temporary project once it is no longer needed. Reflash the
production application with `pio run -t upload` from firmware/ when finished.

Expected result: two lines of white text remain visible on the black OLED.
On library initialization failure, serial reports
`OLED initialization failed!`. A blank screen may still be caused by
wrong wiring or a different display controller even if begin() returns true.
Check power, pin labels, logic levels, SPI wiring and driver compatibility.

The test configures output pins but does not exercise the LEDs/buzzer or
sensor. Keep it on the bench and do not use it as an active water monitor.
