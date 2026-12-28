# Water level monitor

Run these commands from `firmware/` with the ESP32 connected over USB.

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

After one second of settling, the ESP32 samples ELE0 every 20 ms.

- The OLED shows the first sample immediately after settling. It checks for
  changes every 40 ms (up to 25 fps). After the initial full frame, only
  changed regions are sent over software SPI. Each sample moves the
  displayed count 20% of the way toward the latest reading. The bar spans
  the calibrated range and stays full above it.
- Tap to switch between height and smoothed ELE0 counts. Holding the button
  produces one press. Counts are MPR121 filtered data, not picofarads.
- Serial prints one height in cm per 50 samples, starting about two seconds
  after boot. This uses the original one-second average, so the two views
  can differ while pouring.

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

## Firmware layout

Start in `src/main.cpp`. Each loop polls the button, samples the sensor when
due, prints completed averages and updates the outputs and screen.

| File | Responsibility |
| --- | --- |
| `src/button.cpp` | Debounce GPIO34 and report one event per press |
| `src/sensor.cpp` | Configure the MPR121, retry faults, filter live readings and average samples |
| `src/ui.cpp` | Switch views, draw the screen and send changed OLED regions |
| `src/outputs.cpp` | Set safe startup levels and show sensor status on the LEDs |
| `include/calibration.hh` | Convert counts to height using the measured points |
| `include/config.hh` | Define GPIO assignments, sensor registers and timing |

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
