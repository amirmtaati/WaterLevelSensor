# Water Level Sensor

An ESP32-based water level monitor using a coaxial capacitive probe and the
MPR121. A conductive rod and outer pipe form the sensing capacitor. The
sensor's filtered ELE0 reading decreases as the immersed part of this probe
increases. The firmware converts that reading to water height in centimeters.

The current prototype provides a live 128 × 64 OLED, three status LEDs, an
audible warning, a single button and numeric serial output. It is being tested
over USB before moving to battery power and the 3D-printed enclosure.

## Quick start

Install [PlatformIO](https://platformio.org/) with the ESP32 Arduino toolchain.
Open the `firmware/` directory as the PlatformIO project.

From the repository root:

```sh
cd firmware
pio run
pio run -t upload
pio device monitor -b 115200
```

Start the device with the dry probe in its normal mounting position. The
initial measurement appears after about two seconds (settling plus zeroing).
Serial prints one height (cm, two decimal places) per 50 valid samples,
approximately once per second. During filling, the faster OLED value and serial
average may differ.

## Hardware and wiring

All GPIO assignments are defined in [config.hh](firmware/include/config.hh).
The OLED uses software SPI on the existing pins. Power modules according to
their ratings and use a common ground.

| Component | Signal | ESP32 connection |
| --- | --- | --- |
| MPR121 | VCC and GND | 3.3 V and GND |
| MPR121 | SDA / SCL | GPIO22 / GPIO23 |
| MPR121 | ADDR | GND (0x5A) |
| MPR121 | ELE0 | Probe electrode |
| SSD1306 SPI OLED | VCC and GND | 3.3 V and GND |
| OLED | D0 / D1 | GPIO13 / GPIO21 |
| OLED | RES / DC / CS | GPIO14 / GPIO18 / GPIO32 |
| Red / green / blue LEDs | Anode through 330 Ω | GPIO25 / GPIO27 / GPIO26 |
| LEDs | Cathodes | GND |
| Push button | Active-low input | GPIO34, external 10 kΩ pull-up to 3.3 V |
| Push button | Other terminal | GND |
| Active buzzer | Driver input | GPIO19 |

Keep the probe electrodes insulated from one another. Keep the OLED and sensor
wires short and the probe lead away from switching loads. Use a transistor
driver for the buzzer, a suitable supply voltage, and a flyback diode if the
buzzer is electromagnetic. Verify the buzzer's current rating and pinout.
GPIO34 has no internal pull-up on the original ESP32.

## Operation

### Automatic startup zero

1. Before powering the ESP32, ensure the probe is empty, dry and still.
2. Power it on. The screen displays ZEROING while the sensor settles and
   collects its first 50 samples. Wait until it reports "Startup zero ready".
3. Fill the container normally. No additional zeroing is required while
   the device remains powered, including after a sensor communication fault.

A zero is accepted only when the sample mean is between 570 and 640 counts
and the 50 readings span at most eight counts. If the startup batch is
rejected, the monitor uses its original reference table and displays
"Zero skipped: check". Restart with the probe dry if zeroing was skipped.
Shallow water can produce a reading in the dry range, so always start empty.
The firmware does not automatically zero again later in the session.

### Display and settings

The main view displays the fill percentage, measured height in centimeters
and configured maximum. The reference maximum is independent of sensor
calibration. The progress bar includes a marker at the critical height.

| Button action | Function |
| --- | --- |
| Tap on the monitor (no unacknowledged alarm) | Toggle percentage and raw ELE0 counts |
| Tap during an unacknowledged alarm | Mute the buzzer for that alarm |
| Hold for 2 seconds | Open MAX HEIGHT |
| Tap in MAX HEIGHT | Increase maximum by 1 cm (5–40 cm, wraps) |
| Hold in MAX HEIGHT | Advance to CRIT HEIGHT |
| Tap in CRIT HEIGHT | Increase critical height by 1 cm (1 cm to maximum, wraps) |
| Hold in CRIT HEIGHT | Save both settings and return to the monitor |

Maximum and critical height default to 20 cm and 18 cm respectively.
The critical threshold is an independent absolute height. Increasing the
maximum does not increase the critical threshold. Reducing the maximum
below the critical threshold clamps the proposed critical height to the
new maximum before it is edited. Neither setting takes effect until the
final hold to save. Sensor measurements and alarms continue while editing.

If a fresh alarm occurs in settings, the first tap mutes it without changing
the proposed value. Subsequent taps continue editing. The next distinct alarm
re-arms the buzzer. All settings and the zero correction are stored in RAM
and reset at power-off.

```text
fill percentage = 100 * measured height / selected maximum height
```

For example, 10 cm with a maximum of 20 cm displays 50%. With a maximum of
25 cm it displays 40%. The progress bar is capped at full, but the percentage
can exceed 100% to show overfilling. Changing the maximum or critical height
does not change calibration or the measured centimeters. Above 20 cm,
height remains an extrapolated estimate until calibrated at greater heights.

### Indicators and alarm acknowledgement

| Status | Indicator | Audible feedback |
| --- | --- | --- |
| Starting / zeroing | Fast blue blink | Silent |
| Empty | Steady blue | Silent |
| Low (up to 12.5%) | Slow blue blink | Silent |
| Normal | Steady green | Silent |
| Critical (at or above critical height) | Red, 500 ms on / 500 ms off | Two short beeps, repeating every 2.5 s |
| Sensor fault / saturation | Fast red blink | Three short beeps, repeating every 2.5 s |

Tap once to acknowledge an audible alarm. The display shows CRIT MUTE or
FAULT MUTE and the red LED keeps blinking. Muting does not clear the warning.
Sound stays off for that episode and is automatically enabled for the next
critical or fault episode. A fault that occurs during a muted critical alarm
is a new alarm.

Critical status clears below the selected critical height minus 0.5 cm.
Low clears at 15% of the selected maximum. Hysteresis prevents repeated
alerts caused by small reading fluctuations. Threshold defaults, repeat
interval, and maximum-height bounds are configurable in `config.hh`.
Set `BUZZER_ENABLED` to 0 to disable the buzzer entirely.

## Calibration

The MPR121 is configured for a 20 µA charging current and 2 µs charging time.
Here, `C` denotes the **filtered ELE0 count**, not a measurement in
picofarads. The following reference values were measured with the current
probe. The reference calibration spans 0–20 cm. Independent validation remains necessary.

| Height (cm) | C (counts) |
| ---: | ---: |
| 0 | 607.0 |
| 2.5 | 588.2 |
| 5 | 409.5 |
| 7.5 | 345.5 |
| 10 | 295.5 |
| 12.5 | 262.5 |
| 15 | 235.7 |
| 17.5 | 210.5 |
| 20 | 190.0 |

### Derived two-constant linearized formula

To linearize the response, define `x = 1/C` and fit `h = a*x + b`
using the pseudoinverse. Recomputing the fit with the nine measured points gives

```text
h = 5294.14787 / C - 7.72595917    [cm]
```

The gain is 5294.14787 and the offset is −7.72595917. The five-point
fit using the 0, 5, 10, 15 and 20 cm references alone gives
`h = 5527.03352 / C - 8.76912372`. These fits are linear in the reciprocal
count. For comparison, a direct affine fit using all nine counts gives
`h = -0.04141156*C + 24.46827839`.

| Nine-point model | RMSE (cm) | R² |
| --- | ---: | ---: |
| Direct affine | 2.119 | 0.89220 |
| Reciprocal linearized | 0.545 | 0.99286 |

The values are errors on the calibration dataset. Accuracy on independent
measurements has not been established. For reference, direct endpoint normalization
is `h = 20*(607 - C)/(607 - 190)`. A reciprocal model constrained to the
measured empty and full endpoints can also be expressed as

```text
h = 20 * (1/C - 1/607) / (1/190 - 1/607)
  = 5531.41487 / C - 9.11270983
```

Reproduce the nine-point least-squares fit in MATLAB:

```matlab
h = (0:2.5:20)';
C = [607; 588.2; 409.5; 345.5; 295.5; 262.5; 235.7; 210.5; 190];
A = [1 ./ C, ones(size(C))];
theta = pinv(A) * h;             % [gain; offset]
hFit = A * theta;
rmse = sqrt(mean((h - hFit).^2));
R2 = 1 - sum((h - hFit).^2) / sum((h - mean(h)).^2);
```

The reciprocal formula is included in
[`linearizedHeightCm()`](firmware/src/calibration.cpp) for analysis.

### Mapping used by the firmware

The live monitor uses piecewise linear interpolation between the reference
points. For descending counts `C_i` and `C_(i+1)` and corresponding heights
`h_i` and `h_(i+1)`, the equation is

```text
h = h_i + (h_(i+1) - h_i) * (C_i - C) / (C_i - C_(i+1))
```

This returns the measured height at each calibration knot. A successful dry
zero adjusts only the two segments below 5 cm, with a three-count deadband
around empty. Higher levels retain the original table.

The reciprocal fit is retained as a mathematical reference because it does
not match every endpoint exactly, particularly in shallow water. Above
20 cm, the current monitor extrapolates the last segment and labels the
OLED value as an estimate. Add measured points at greater heights to
calibrate that range.

## Firmware architecture

```text
            button.cpp
                 |
                 v
             main.cpp  ------> sensor.cpp ------> MPR121 (I2C)
                 |                 |
                 |                 +-----------> calibration.cpp
                 |
                 +-----------> outputs.cpp ----> LEDs / buzzer
                 +-----------> ui.cpp ---------> SSD1306 (SPI)
                 +-----------> Serial
```

Each module exposes a small function interface. Hardware state remains in its
own module. The main loop coordinates them without application-level delays.
Timing uses unsigned 32-bit millisecond differences so timer rollover is
handled correctly.

See [firmware/README.md](firmware/README.md) for the module responsibilities,
development tests and bench checklist.

## Limitations and next steps

- Dry and shallow-water readings can overlap. Zero only with a genuinely
  empty, settled probe and validate shallow readings again after calibration.
- Temperature, water composition, probe geometry, mounting and electrical
  interference can change the relationship between counts and height.
- Warning thresholds use the filtered estimated height. This prototype
  is a monitoring aid and must not be the sole overflow protection.
- Battery regulation, battery monitoring, power management and enclosure
  validation are still to be completed.
