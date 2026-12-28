# Water level monitor

Run these commands from `firmware/` with the ESP32 connected over USB.

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

The first reading takes about two seconds. After a one-second settling period,
the ESP32 averages 50 samples spaced 20 ms apart. Serial prints one height
in cm per line. Tap the button to switch the OLED between height and averaged
ELE0 counts. Holding it produces one press. Counts are MPR121 filtered data,
not picofarads.

| Device | ESP32 GPIO |
| --- | --- |
| MPR121 at 0x5A, probe on ELE0 | SDA 22, SCL 23 |
| SSD1306 128x64, software SPI | D0 13, D1 21, RES 14, DC 18, CS 32 |
| Button | 34, external pull-up to 3.3 V, pressed to GND |
| LEDs | Red 25, green 27, blue 26 |
| Buzzer | 19 |

Green means a reading is available. Red means a sensor error or saturation.
In that case the firmware clears the displayed height, pauses serial output
and retries every two seconds. Blue and the buzzer stay off. Outputs assume
active-high wiring. The original OLED test is in `examples/oled_smoke/`.

## Bench check

1. Keep the rod installed. Tap for counts and compare empty, 2.5, 10 and
   20 cm against 607, 588.2, 295.5 and 190. Repeat while draining.
2. The starting settings in `include/config.hh` use 20 µA and 2 µs. Confirm
   they reproduce your measurements before relying on the heights. Sensor
   settings, mounting and water can all change the counts.
3. If necessary, replace the nine entries in `include/calibration.hh` with
   steady averages at 2.5 cm intervals from 0 to 20 cm. Keep the values
   strictly decreasing. Recheck the small difference between empty and
   2.5 cm. Verify at intermediate heights such as 6 and 13 cm.
4. The firmware interpolates between adjacent points. Counts above the
   empty value give zero. Below 190, the last slope gives an estimate.
   The OLED flags it, while serial remains numeric. Extend the table with
   measurements at 22.5 and 25 cm to calibrate that range.

For a quick check of the conversion logic on a computer, run

```sh
g++ -std=c++11 -Iinclude test/calibration.cpp -o /tmp/check-level && /tmp/check-level
```
