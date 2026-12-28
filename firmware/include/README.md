# Firmware interfaces and configuration

[Firmware guide](../README.md) · [Implementation](../src/README.md)

The headers define the small public interfaces used by the production
application and host tests. Implementations live in src/. Prefer changing
configuration values here rather than duplicating numbers across modules.

## Public interfaces

| Header | Public types / functions |
| --- | --- |
| [config.hh](config.hh) | Pin assignments, addresses, timing and default thresholds |
| [calibration.hh](calibration.hh) | Reference count table, `heightCm`, `calibratedHeight`, `linearizedHeightCm` |
| [sensor.hh](sensor.hh) | `Measurement`, `SensorState`, `ZeroState`, `sensorInit`, `sensorUpdate` |
| [button.hh](button.hh) | `ButtonEvent` (None, Tap, Hold), `buttonInit`, `buttonUpdate` |
| [settings.hh](settings.hh) | `Settings` (active maximum and critical heights) |
| [outputs.hh](outputs.hh) | `Status`, `OutputState`, `isAlarm`, `outputsInit`, `outputsUpdate` |
| [ui.hh](ui.hh) | `uiInit`, `uiInput`, `uiUpdate` |

## Configuration reference

For connections see the [full wiring table](../../docs/hardware.md).

| Macro | Default | Unit / meaning |
| --- | ---: | --- |
| MPR_ADDR | 0x5A | I2C address |
| MPR_CONFIG1 / MPR_CONFIG2 | 0x14 / 0x62 | MPR121 charge/filter settings |
| OLED_WIDTH / OLED_HEIGHT | 128 / 64 | Pixels |
| OLED_FRAME_MS | 40 | ms, target frame check |
| DEBOUNCE_MS | 50 | ms, stable button input |
| BUTTON_HOLD_MS | 2000 | ms, hold event |
| DEFAULT_MAX_HEIGHT_CM | 20 | cm, initial percentage reference |
| MIN_MAX_HEIGHT_CM / MAX_MAX_HEIGHT_CM | 5 / 40 | cm, allowed maximum range |
| DEFAULT_CRITICAL_HEIGHT_CM | 18 | cm, initial warning threshold |
| MIN_CRITICAL_HEIGHT_CM | 1 | cm, lowest critical setting |
| CRITICAL_HYSTERESIS_CM | 0.5 | cm, critical release margin |
| ALARM_REPEAT_MS | 2500 | ms, repeat period |
| LOW_LEVEL_RATIO | 0.125 | Fraction of maximum |
| LOW_HYSTERESIS_RATIO | 0.025 | Additional release margin fraction |
| BUZZER_ENABLED | 1 | Compile-time active buzzer enable |
| SAMPLE_INTERVAL_MS | 20 | ms, sample target |
| SAMPLE_COUNT | 50 | Samples per batch |
| SENSOR_SETTLE_MS | 1000 | ms, sensor settling |
| SENSOR_RETRY_MS | 2000 | ms, fault retry |
| SENSOR_TIMEOUT_MS | 25 | ms, I2C timeout |
| LIVE_SMOOTHING | 0.2 | EMA weight of newest sample |
| ZERO_MAX_SPREAD | 8 | counts, allowable initial span |
| ZERO_FEEDBACK_MS | 1800 | ms, startup feedback duration |

Calibration-specific constants live separately in calibration.hh: uniform
2.5 cm spacing, descending count table, dry range 570–640, wet-empty
reference 576, deadband 3 counts, and gain/offset for the reciprocal
least-squares fit. The runtime shallow segment uses a default empty cutoff
of 573 counts and preserves the original 5 cm-and-up calibration.

### Shared data

- `Measurement.state`: WarmingUp, Ready or Fault. Only Ready means a live
  height is available. `counts` is smoothed ELE0; `cm` is the mapped
  height. `dryCounts` is the accepted startup mean (0 means use the measured
  wet-empty reference). `zero` records the current startup/feedback phase.
- `Settings.maxHeightCm`: positive reference height for percentage and low
  warning. `criticalHeightCm` must be within 1..maxHeightCm under defaults.
- `OutputState.status`: the current derived operating status.
  `muted` represents acknowledgement for the current alarm episode.
  `acknowledged` is an event flag, true only if this update consumed the tap.

Configuration checks in config.hh enforce basic valid ranges at compile
time. Changing the timing or MPR121 settings can affect responsiveness or
calibration. Review [calibration](../../docs/calibration.md) and rerun tests
before using the new build.
