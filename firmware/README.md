# Firmware development

See the [project README](../README.md) for wiring, operation, calibration
equations and the reference measurements.

## Modules

| File | Responsibility |
| --- | --- |
| `src/main.cpp` | Coordinate updates and publish completed serial averages |
| `src/sensor.cpp` | MPR121 configuration, sampling, smoothing, zeroing and recovery |
| `src/calibration.cpp` | Piecewise linear conversion and reciprocal reference formula |
| `src/button.cpp` | Debounced tap and hold events |
| `src/outputs.cpp` | Level status, LED patterns and buzzer timing |
| `src/ui.cpp` | View changes, maximum-height setting, OLED drawing and partial framebuffer transfer |
| `include/config.hh` | GPIO assignments, MPR121 registers, timing and warning settings |
| `include/calibration.hh` | Reference readings, spacing and dry-calibration parameters |

Use the corresponding header when calling a module. Keep shared state limited
to the measurement and selected maximum passed through `main.cpp`. Implementation details stay
private in each source file. Do not introduce blocking delays into the
application loop. Library I/O and OLED transfers take a finite amount of time,
so sampling and rendering intervals are targets rather than hard deadlines.

The OLED checks for updates every 40 ms. Only changed page regions are sent
after the initial full frame, reducing flicker and unnecessary SPI traffic.
The sensor samples every 20 ms, using exponential smoothing for the live
display and independent 50-sample means for serial. The sensor checks its
register configuration before reporting each completed average. On failure
or saturation it invalidates the displayed height, pauses serial readings
and retries after two seconds. The temporary dry calibration is retained
through sensor recovery. Startup zeroing is attempted only once after a
valid initial sample batch. The maximum-height setting controls both the
percentage calculation and alarm thresholds without changing calibration.

## Build and tests

The pinned PlatformIO platform and Adafruit dependencies are in
`platformio.ini`. From this directory:

```sh
pio run -t clean
pio run
pio run -t upload
pio device monitor
```

Run the hardware-independent regression tests from this directory using
GCC or another C++11-compatible host compiler:

```sh
sh test/run.sh
```

The tests cover all calibration knots, the reciprocal fit, dry zero and
monotonicity, automatic zero and rejection of wet/unstable startup readings,
maximum-height adjustment and wrapping, percentage calculation, boot with
the button held, debouncing, alarm hysteresis,
timer rollover, configuration loss, bus failure, sensor disconnection,
OLED initialization failure, and partial window transfers reconstructed
in simulated display memory. They exercise the production source files
against lightweight hardware doubles. They cannot establish actual
electrical stability or measurement accuracy.

## Bench checklist

1. Confirm all GPIO assignments match the project wiring and power the
   ESP32 from USB. Keep the dry rod in its normal mounting position.
2. Wait for automatic zeroing and confirm a stable 0 cm and 0% display
   with a zero serial reading. Tap to check ELE0 counts.
3. Check 2.5, 5, 10, 15 and 20 cm against a ruler with the probe installed.
   Repeat while draining and measure intervening levels.
4. At 10 cm, confirm 50% with the default maximum. Hold the button, tap
   five times to set 25 cm, and hold again to save. Confirm 40% and the
   same measured height. Restore 20 cm before testing the warning.
5. Fill past 18 cm. Verify the red LED, two beeps and high warning. Lower
   the level below 17.5 cm and check the warning clears.
6. Turn off power before disconnecting the MPR121. Restart with the module
   disconnected and verify fault status. Power off, reconnect and restart.
7. Verify stable OLED updates, including when LEDs and the buzzer operate.
   Confirm the actual buzzer rating and driver circuit.
8. For actual battery operation, test the regulator, current consumption,
   brownout behavior and runtime separately.

The original standalone OLED test is available in `examples/oled_smoke/`.
It can be used when troubleshooting the display wiring.
