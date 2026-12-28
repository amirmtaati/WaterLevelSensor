# Firmware development

[Project overview](../README.md) · [Hardware](../docs/hardware.md) ·
[Calibration](../docs/calibration.md) · [User guide](../docs/user-guide.md)

This is a small function-based Arduino/C++ firmware for the ESP32. Modules
own their hardware and local state. The application coordinator passes
measurements and settings between them. No RTOS task architecture, dynamic
application allocation or flash settings persistence is required.

## Build and upload

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/index.html)
or use the PlatformIO IDE extension and open this directory.

The environment in [platformio.ini](platformio.ini) pins:

| Item | Version / target |
| --- | --- |
| ESP32 platform | espressif32 6.10.0 |
| Board | esp32dev |
| Framework | Arduino |
| Adafruit MPR121 | 1.2.1 |
| Adafruit SSD1306 | 2.5.18 |
| Adafruit GFX | 2.0.1 |
| Adafruit BusIO | 1.17.4 |
| Serial monitor | 115200 baud |

From `firmware/`:

```sh
pio run
pio run -t upload
pio device monitor
```

If multiple devices are connected, use `pio device list` and specify
`--upload-port PORT` / `--port PORT` as appropriate. Close other serial
monitors before upload. For a clean build use `pio run -t clean` first.

## Directory structure

| Directory | Purpose |
| --- | --- |
| [include/](include/README.md) | Public module interfaces, constants and types |
| [src/](src/README.md) | Production implementation |
| [test/](test/README.md) | Host tests against lightweight hardware doubles |
| [examples/](examples/README.md) | Isolated hardware diagnostics |

## Architecture

```mermaid
flowchart TD
    Button[Button GPIO] --> BT[buttonUpdate]
    BT --> Main[main loop]
    MPR[MPR121 / I2C] --> S[sensorUpdate]
    CAL[calibration] --> S
    S --> Main
    Main -->|Complete average| Serial[Serial]
    Main -->|Measurement and Settings| OUT[outputsUpdate]
    OUT --> LEDs[LEDs and buzzer]
    OUT -->|Acknowledgement and status| Main
    Main --> UI[uiInput / uiUpdate]
    UI --> OLED[SSD1306 software SPI]
    UI -->|Confirmed settings| Main
```

`setup()` starts serial, outputs, button, OLED and the sensor. Each loop
polls button events, handles a hold (which may commit settings), samples
when due, updates alarms and indicators, passes an unconsumed tap to the
UI, and updates the display. An alarm acknowledgement consumes the tap
before the menu sees it. No application-level blocking delays are used in
this loop; individual library I/O calls still take finite time.

## Configuration

Most settings are in [config.hh](include/config.hh). See the
[header guide](include/README.md) for the types, units and full list.

| Function | Target interval |
| --- | ---: |
| Sensor sample | 20 ms |
| Completed serial batch | 50 valid samples (~1 s) |
| Initial or recovery settling | 1,000 ms |
| Sensor fault retry | 2,000 ms |
| I2C transaction timeout | 25 ms |
| OLED frame check | 40 ms |
| Button debounce / hold | 50 ms / 2,000 ms |
| Alarm repetition | 2,500 ms |

Timing uses unsigned millisecond differences for rollover-safe comparisons.
These are cooperative scheduling targets, not real-time deadlines.
At 20 ms per sample, EMA coefficient 0.2 yields a deliberately responsive
smoothed display, while independent serial means provide slower logging.

The OLED redraws its RAM framebuffer and transfers only changed page
regions following the initial full frame. Do not reinitialize or send a
full frame every loop: unnecessary software SPI traffic can cause flicker
and delay measurement updates.

A sensor failure or saturation invalidates the displayed height and pauses
serial. Recovery attempts restore the pinned sensor registers and retain
the startup dry correction for the remainder of the ESP32 session.
The OLED has no runtime retry path; display init failure is handled without
preventing the measurement and alarm logic from running.

## Testing changes

Run from `firmware/`:

```sh
sh test/run.sh
pio run
```

See [test coverage and bench checklist](test/README.md). The host test suite
runs the real source with fake Arduino, Wire, MPR121 and OLED interfaces.
It cannot validate electrical behavior, real SPI timing, waterproofing or
independent measurement accuracy.

## Development conventions

- Keep each hardware concern in its own module. Prefer small functions and
  file-local state over unnecessary abstractions.
- Keep hardware pin assignments and shared timing defaults in config.hh;
  update documentation when they change.
- Pass the minimal public data between modules; keep communication details
  inside their driver implementation.
- Use non-blocking timing with unsigned millisecond subtraction. No delays
  for LED patterns, menu input, alarm repetition or the main sampling loop.
- Keep units explicit in names (Cm, Ms, Counts, Ratio) and handle invalid
  sensor data before publishing a value or evaluating thresholds.
- Preserve alarm acknowledgement priority and transaction-like setting
  edits; a draft must not affect active settings until the final hold.
- Update calibration and its tests together. Note the limits of the actual
  reference range rather than inferring accuracy from a fit statistic.
- Avoid committing generated `.pio/` build products. Add focused host tests
  for behavior changes, then compile and perform a real-device smoke test.

