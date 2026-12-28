# Water Level Sensor

A standalone capacitive water-level monitor built around an **ESP32**, an
**MPR121**, and a coaxial pipe-and-rod probe. The system estimates water height
without moving floats, displays it on a 128 × 64 OLED and warns when the level
passes a user-configurable critical height.

This is an engineering prototype: the firmware and CAD are maintained in this
repository; independent measurement validation, battery operation and a fully
tested enclosure are still in progress.

## Features

- Live water height in centimeters, fill percentage and a progress bar with a
  critical-height marker.
- Raw sensor-count view for calibration and diagnostics.
- Automatic dry zero at startup, once per power session.
- Configurable maximum height (5–40 cm) and critical height (1 cm up to the
  maximum), using one button.
- Three status LEDs, repeating audible warnings and one-tap alarm
  acknowledgement. The red LED continues blinking while an alarm is muted.
- Smoothed live measurements and numeric serial output for logging.
- Automatic recovery from sensor communication faults; no application-level
  blocking delays in the main loop.
- Parametric FreeCAD probe design, STL exports and host-side regression tests.

## Documentation

| Start here | What it covers |
| --- | --- |
| [User guide](docs/user-guide.md) | Startup, OLED, button and warning behavior |
| [Hardware guide](docs/hardware.md) | Components, full wiring, power and troubleshooting |
| [Calibration guide](docs/calibration.md) | Data, pseudoinverse, formulas, MATLAB and validation |
| [Mechanical design](design/README.md) | FreeCAD parameters, assembly and known issues |
| [STL files](design/STL/README.md) | Print candidates, sizes and fit checks |
| [Firmware development](firmware/README.md) | Build, architecture, configuration and maintenance |
| [Source modules](firmware/src/README.md) | Implementation and data flow |
| [Header interfaces](firmware/include/README.md) | Public functions, types and settings |
| [Examples](firmware/examples/README.md) | OLED smoke test |
| [Tests](firmware/test/README.md) | Host-side regression tests and physical bench checklist |

## Quick start

1. Assemble the electronics using the [wiring guide](docs/hardware.md). Use USB
   power for initial testing.
2. Install [PlatformIO](https://platformio.org/) and clone this repository.
3. Build and flash from the repository root:

   ```sh
   cd firmware
   pio run
   pio run -t upload
   pio device monitor -b 115200
   ```

4. Power or reset the ESP32 with the probe dry, empty and installed in its
   normal mounting position. Allow approximately two seconds for settling and
   automatic zeroing. Check the startup feedback.
5. Fill slowly and compare the displayed height with a ruler while the probe
   is installed. Serial prints one numeric height in cm, with two decimal
   places, per 50 valid samples (about once per second).

Use **GPIO22 for SDA and GPIO23 for SCL**. The current OLED data pin is
**GPIO21**, not GPIO12. All current pins are defined in
[`firmware/include/config.hh`](firmware/include/config.hh).

| Peripheral | ESP32 GPIO |
| --- | --- |
| MPR121 SDA / SCL | 22 / 23 |
| OLED D0 (CLK) / D1 (MOSI) | 13 / 21 |
| OLED RES / DC / CS | 14 / 18 / 32 |
| Red / green / blue LED | 25 / 27 / 26 |
| Active-low button (external pull-up) | 34 |
| Active buzzer driver input | 19 |

See the hardware guide for power, resistors and the driver circuit.

## Measurement principle

The installed probe behaves as a variable capacitance as the immersed length
changes. The MPR121 is a capacitive-sensing controller; its filtered ELE0
output is a digital count, **not a capacitance in pF**. With the current
hardware/configuration, counts decrease as water height increases.

```mermaid
flowchart LR
    A[Pipe and rod probe] --> B[MPR121 ELE0]
    B -->|I2C| C[ESP32 sampling and calibration]
    C --> D[OLED and serial]
    C --> E[LEDs and buzzer]
    F[Push button] --> C
```

The nine-point calibration gives the original reciprocal linearized
least-squares model:

```text
h = a / C + b
a = 5294.14787
b = -7.72595917
```

Here `h` is height in cm and `C` is the filtered ELE0 count. This model is
linear in `x = 1/C`. Its calibration-set RMSE is 0.545 cm and R² is 0.99286;
these are fit statistics, not independently measured accuracy.

The **running firmware uses piecewise linear interpolation** from 5 cm
upwards and a separate empty-water correction below 5 cm. A fully withdrawn
but wet probe was measured at 576 counts; the default empty cutoff is now
573 counts (3-count margin). The original 2.5 cm count overlaps the empty
range, so shallow levels cannot be reliably distinguished. The two-constant
fit and original reference table are retained for analysis. Measurements above the 20 cm reference range
are extrapolated and marked as estimates on the display. See the
[calibration guide](docs/calibration.md) for the original measurements,
derivations and reproducible MATLAB code.

## Controls at a glance

| Action | Result |
| --- | --- |
| Tap while monitoring | Switch between level and ELE0 counts |
| Tap during an unacknowledged alarm | Mute sound for that alarm episode |
| Hold for 2 seconds | Enter maximum-height settings |
| Tap in settings | Increase proposed value by 1 cm (wraps at upper bound) |
| Hold in MAX HEIGHT | Advance to CRIT HEIGHT |
| Hold in CRIT HEIGHT | Apply both settings and return to level |

Default maximum: **20 cm**. Default critical height: **18 cm**. Both settings
are held in RAM and reset at power-off. The percentage is calculated as
`100 * measured height / maximum height`, not as a volume measurement.
The critical height is an independent absolute height.

## Repository layout

```text
WaterLevelSensor/
├── README.md
├── docs/                    Hardware, calibration and operating guides
├── design/
│   ├── waterLevelSensor.FCStd
│   ├── waterLevelSensorAssembly.FCStd
│   └── STL/                 Printable mesh candidates
└── firmware/
    ├── platformio.ini       ESP32 environment and pinned libraries
    ├── include/             Module interfaces and configuration
    ├── src/                 Application and hardware modules
    ├── examples/           Standalone diagnostic sketches
    └── test/               Host-side regression tests and fakes
```

## Verification and development status

From `firmware/`, run `pio run` to build the ESP32 application and
`sh test/run.sh` for the hardware-independent regression suite.

- [x] Modular measurement and UI firmware
- [x] Calibration table, reciprocal model and dry-zero correction
- [x] Configurable maximum/critical height and alarm acknowledgement
- [x] Host regression suite
- [ ] Independent accuracy and repeatability validation across the probe range
- [ ] Battery regulator selection, current measurements and runtime testing
- [ ] Resolve CAD assembly joint errors and validate printed fit
- [ ] Validate a complete enclosure and long-duration water-exposure behavior

This prototype is not certified or intended as the sole protection against
overflow. Keep mains electricity, batteries and unprotected electronics away
from water. Verify the physical device before relying on any warning.

