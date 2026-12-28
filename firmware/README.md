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
- Tap and release to switch between height and smoothed ELE0 counts.
  Hold for two seconds only when the probe is empty. Counts are MPR121 filtered data, not picofarads.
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

## Set zero after power-up

1. Leave the probe in its normal mounting with no water touching it.
   Let any droplets drain and wait for a steady reading.
2. Hold the button for two seconds. Release when ZEROING appears, then
   keep the probe still for one second. Look for "Zero set for session".
3. If rejected, check the raw counts and repeat. The 50 new samples must
   span at most eight counts with a mean between 570 and 640. The previous
   zero stays active on rejection. Zeroing restarts the serial average.

Only zero when empty. Shallow water can give the same reading as a dry
probe. The firmware never assumes the probe is dry on startup. It keeps
the correction in RAM until power-off or reset. Both the OLED and serial
use the correction. A three-count band suppresses small dry fluctuations.
The curve below 5 cm is adjusted to match the new reference. Retest shallow
levels with a ruler. Measurements at 5 cm and higher use the original curve.

## Indicators and warnings

The percentage and bar show height relative to the calibrated 20 cm range,
not volume. The small mark above the bar indicates the high warning.
Readings above the calibrated range are estimates.

| State | LED | Sound on entry |
| --- | --- | --- |
| Starting or zeroing | Fast blue blink | Silent |
| Empty | Steady blue | Silent |
| Low, up to 2.5 cm | Slow blue blink | Silent |
| Normal | Steady green | Silent |
| High, from 18 cm | Red blink | Two short beeps |
| Sensor fault or saturation | Fast red blink | Three short beeps |

Low clears at 3 cm and high clears below 17.5 cm to prevent repeated
alerts near a threshold. A fault hides the height, stops serial readings
and retries the sensor every two seconds. This is a measurement aid.
Do not rely on it as the sole overflow protection.

Outputs assume active-high LEDs and an active buzzer with a transistor
driver on GPIO19. Set BUZZER_ENABLED to 0 in `include/config.hh` for silent
operation. The original OLED test is in `examples/oled_smoke/`.

## Firmware layout

Start in `src/main.cpp`. Each loop polls the button, samples the sensor when
due, prints completed averages and updates the outputs and screen.

| File | Responsibility |
| --- | --- |
| `src/button.cpp` | Debounce GPIO34 and distinguish taps and holds |
| `src/sensor.cpp` | Configure the MPR121, retry faults, filter live readings and average samples |
| `src/ui.cpp` | Switch views, draw the screen and send changed OLED regions |
| `src/outputs.cpp` | Classify levels and time LED and buzzer patterns |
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
