# User guide

[Project overview](../README.md) · [Wiring](hardware.md) ·
[Calibration](calibration.md)

## Start measuring

1. Install the probe in its intended position with the tank empty and the
   sensing area dry. Ensure the water level is stable.
2. Apply power. STARTING/ZEROING appears while the MPR121 settles and the
   first 50 samples are collected (approximately two seconds in total).
3. Look for `Startup zero ready`. If the screen shows
   `Zero skipped: check`, the startup batch did not match the acceptable dry
   range/spread. Empty and dry the probe, then restart if possible.
4. Fill the tank; observe the live height and fill percentage. Do not
   restart with the probe immersed.

The zero decision occurs once per power session, not on every measurement.
The firmware accepts a mean of 570–640 counts with a spread no greater than
8 counts; a shallow-water reading can fall in that range, so it is not a
guarantee the tank is dry. Zero correction survives MPR121 recovery within
the same ESP32 session, but is lost on power-off.

After withdrawing the wet probe, the default cutoff of 573 counts maps the
observed 576-count empty reading to 0 cm without requiring a restart. Allow
the live filter and serial batch to settle. Residual wetting and genuine
shallow water can overlap: the original 2.5 cm reading now also maps to zero.
The range below 5 cm is approximate; use the [calibration guide](calibration.md)
to validate it before relying on shallow alarms.

## OLED views

```text
LEVEL          NORMAL
 50%          10.0cm
              MAX 20cm
[==========         ] ^
CRIT 18cm Hold:menu
```

Illustration of the level view (not a pixel-exact screenshot). The fill bar
has a marker at the selected critical height. A tap switches to the ELE0
view, which displays the smoothed sensor count. If there is an active,
unacknowledged audible alarm, the tap mutes it first.

`percentage = 100 * measured height / maximum height`

For example, 10 cm is 50% with a 20 cm maximum, or 40% with a 25 cm maximum.
The bar fills up to 100%, but the displayed percentage can exceed 100%.
Percentage represents the height fraction; it equals volume fraction only
for a constant-cross-section container (with a consistent reference).

## Configure the maximum and critical heights

| Action | Result |
| --- | --- |
| Hold approximately 2 s | Open MAX HEIGHT |
| Tap | Increase the proposed maximum by 1 cm; after 40, wrap to 5 |
| Hold approximately 2 s | Advance to CRIT HEIGHT |
| Tap | Increase proposed critical height by 1 cm; after the maximum, wrap to 1 |
| Hold approximately 2 s | Apply both settings and return to LEVEL |

Release the button after each hold; a hold fires once, and release does
not count as a tap.

The maximum defaults to 20 cm, critical to 18 cm. They are independent
heights. Increasing the maximum does not automatically increase the critical
height; reducing it below the previous critical clamps the proposed critical
to the new maximum before critical-height editing. Until the last hold,
the active settings remain unchanged. Measurements and alarms stay active
throughout editing. If a new alarm occurs, its first tap is consumed by
mute and does not change the draft value.

The settings are session-only; they do not persist to flash. To change the
default values permanently, edit [config.hh](../firmware/include/config.hh)
and reflash. The allowable maximum height is not the calibrated measurement
range: above 20 cm the existing calibration extrapolates.

## Indicators and warnings

| Status | LED | Sound |
| --- | --- | --- |
| Starting / zeroing | Blue, 150 ms on/off | Silent |
| Empty (below 0.05 cm) | Blue, steady | Silent |
| Low (at or below 12.5% of max, unless empty/critical) | Blue, 800 ms on/off | Silent |
| Normal | Green, steady | Silent |
| Critical (at or above critical height) | Red, 500 ms on/off | Two beeps every 2.5 s |
| Fault / saturation | Red, 200 ms on/off | Three beeps every 2.5 s |

The state uses the smoothed estimated height. Critical releases below the
configured height minus 0.5 cm; low releases at 15% of the maximum. This
hysteresis reduces chatter near thresholds. The critical state has priority
over normal/low, and sensor faults override height status.

### Mute a warning

Tap once to mute the current audible alarm. The red LED remains blinking
and the header shows CRIT MUTE or FAULT MUTE. The alarm re-arms automatically
after the condition clears and returns, or if a distinct fault or critical
state occurs. Another tap after acknowledgement is a normal UI input.

If the buzzer is disabled at build time, there is no audible alarm to mute.

### Measurement or sensor fault

The firmware stops numeric serial output during a fault. The OLED displays
fault/retry feedback instead of reporting a misleading zero height. The
sensor is retried after two seconds and settles for roughly one second
after a successful reinitialization. The OLED footer labels heights above
20 cm as estimates (or shows abbreviated estimate feedback during an alarm).

A missing or failed OLED may prevent using the settings interface, but
measurements, LEDs, serial and buzzer still run when the sensor is working.
The firmware does not currently attempt OLED reinitialization at runtime.

## Shutdown

Use the power switch or safely disconnect USB. Empty/dry the sensor before
the next power-on. Settings and initial zero correction reset at power-off.
Use independent overflow protection; do not rely exclusively on this monitor
to prevent flooding.
