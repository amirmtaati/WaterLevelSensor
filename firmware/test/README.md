# Regression and bench testing

[Firmware guide](../README.md) · [Calibration guide](../../docs/calibration.md)

## Run the host suite

From firmware/ with a POSIX shell and a C++11-capable host compiler:

```sh
sh test/run.sh
# Optional alternative compiler
CXX=clang++ sh test/run.sh
```

[run.sh](run.sh) compiles with `-std=c++11 -Wall -Wextra -Werror` into a
temporary directory, runs the pure calibration binary, then runs the
firmware binary in five fresh processes with different scenarios. An
assertion failure or compile error stops the script with a nonzero exit
status. No physical ESP32 or PlatformIO toolchain is needed for these tests.

| Test | Coverage |
| --- | --- |
| [calibration.cpp](calibration.cpp) | All reference knots, interpolation, extrapolation, reciprocal-fit RMSE, wet-empty cutoff, dry deadband, preserved 5 cm-and-up knots and monotonicity |
| [firmware.cpp](firmware.cpp), normal | Startup zero, full immersion followed by 576-count withdrawal and refill, button held at boot, views, draft settings, wrap/clamp, percent, alarm priority, blinking, mute, re-arm, faults/recovery, saturation and OLED regions |
| no-screen | Same relevant measurement/output behavior with OLED unavailable |
| bus-fault | Startup I2C failure and recovery |
| wet-boot | Reject startup mean outside dry range |
| unstable-boot | Reject unstable initial batch; do not zero later in the session |
| [fakes/](fakes/README.md) | Lightweight Arduino, Wire and Adafruit doubles shared by integration tests |

The harness observes simulated pins, elapsed time, serial output and
simulated display memory. It checks that unchanged display data does not
get transmitted repeatedly and that only one full frame is sent for a
successful screen initialization. These tests do not establish real I2C/SPI
timing or physical accuracy.

Also compile for the actual ESP32 environment:

```sh
pio run
```

## Physical acceptance checklist

Record actual observed values; passing host tests is not a substitute for
bench testing.

| Step | Procedure | Expected |
| --- | --- | --- |
| 1 | Dry mounted probe, USB power, reset | Starting/zeroing, then stable 0 cm and 0%; serial once per batch |
| 2 | Tap after startup | LEVEL/ELE0 alternate; no double event |
| 3 | Compare at 2.5, 5, 10, 15, 20 cm and intermediate heights | Record measured errors against ruler with probe installed, both filling and draining; shallow water may map to zero |
| 3a | Fully immerse, withdraw the wet probe, wait for the readings to settle, then refill (repeat) | At 576 counts the displayed height and serial return to 0 cm, blue LED is steady and alarm stops without restart; 5 cm mapping is unchanged |
| 4 | At 10 cm, set max from 20 to 25, retain critical 18, save | Percent changes from 50% to 40%; height unchanged |
| 5 | Change max/critical in settings without final hold | Active alert thresholds remain unchanged until commit |
| 6 | Fill above the 18 cm default critical threshold | Red LED alternates every 500 ms; repeating double beep |
| 7 | Tap to mute | Sound stops; CRIT MUTE; red LED keeps blinking |
| 8 | Lower below 17.5 cm, then fill to 18+ cm | Alert clears and next distinct alarm sounds |
| 9 | Configure a new critical height and test it | Warning follows saved height; measured cm unaffected |
| 10 | Power off, disconnect MPR121, restart | Fault warning; numeric serial paused. Restore safely with power off |
| 11 | Observe OLED during filling, settings and alarm | No unnecessary full-frame flashes; warnings remain readable |
| 12 | Reboot with button held | No menu entry until release and new input |
| 13 | Reboot with probe dry; inspect settings | Default heights restored; new startup zero |
| 14 | Test at validated additional heights when available | Any reading above 20 cm is an estimate until the model is extended |
| 15 | Test proposed battery regulator separately | Stable supply during buzzer/display load and acceptable measured runtime |

For real recovery testing while powered, only simulate faults through a safe
isolated test fixture or controlled sensor power path. Do not hot-unplug
unprotected wiring or work on wet energized hardware.

Suggested bench log: date, firmware commit, probe revision, power supply,
water type, reference height, actual measurement, error, status, observed
LED/buzzer, pass/fail and notes. Save validation data separately from
calibration observations.
