# Production source

[Firmware guide](../README.md) · [Public interfaces](../include/README.md)

| File | Responsibility |
| --- | --- |
| [main.cpp](main.cpp) | Setup, cooperative loop and serial height publication |
| [sensor.cpp](sensor.cpp) | I2C initialization, fixed MPR121 register configuration, batches, smoothing, dry zero, fault recovery |
| [calibration.cpp](calibration.cpp) | Pure count-to-height conversion and reciprocal reference fit |
| [button.cpp](button.cpp) | Debounced active-low tap/hold events |
| [outputs.cpp](outputs.cpp) | Status, hysteresis, LED patterns, repeating buzzer and acknowledgement |
| [ui.cpp](ui.cpp) | SSD1306 views, settings drafts, partial display synchronization |

## Measurement pipeline

```mermaid
flowchart TD
    A[Read ELE0 every 20 ms] --> B{Valid count?}
    B -->|No| C[Invalidate measurement and retry]
    B -->|Yes| D[Accumulate batch]
    D --> E{Initial zero pending?}
    E -->|Yes| F[Wait for complete batch and decide dry correction]
    E -->|No| G[EMA and calibrated live height]
    D --> H{50 readings?}
    H -->|Yes| I[Verify registers and convert batch mean]
    I --> J[Serial height in cm]
    F --> K[Set initial live height]
    K --> G
    G --> L[Outputs and OLED]
```

The sensor module owns the MPR121 and batch counters; it returns true when
a complete, valid average is available. In a fault, no average is published.
The calibration module has no Arduino dependency, making it independently
testable. See the [equations and data](../../docs/calibration.md).

## Button, settings and alarms

The button module waits for a stable transition and emits a Tap on release
unless a Hold was already emitted. A button held at boot must first be
released. The main loop handles Hold before sampling and outputs, allowing
a final Hold to commit settings immediately. It routes Tap to outputs first;
if the tap acknowledges an active audible alarm, it is not sent to uiInput.

```mermaid
stateDiagram-v2
    [*] --> Level
    Level --> Counts: Tap
    Counts --> Level: Tap
    Level --> MaxHeight: Hold
    Counts --> MaxHeight: Hold
    MaxHeight --> MaxHeight: Tap +1 / wrap
    MaxHeight --> CriticalHeight: Hold
    CriticalHeight --> CriticalHeight: Tap +1 / wrap
    CriticalHeight --> Level: Hold apply both
```

This describes UI transitions after alarm acknowledgement routing. Alerts
remain active in every view, including settings. UI edits use a draft;
the active Settings object is replaced only on the final Hold.

Status selection prioritizes Fault, Zeroing/Starting, Critical, then
Empty/Low/Normal. Critical and Low use hysteresis. On any change of status,
the output module resets its alarm timer and muted flag. An acknowledged
critical/fault alarm continues its LED pattern without sound until the
state changes. See [user guide](../../docs/user-guide.md) for the visible
behavior.

## Display update details

The Adafruit SSD1306 library owns a 1024-byte framebuffer (128 × 64 / 8).
The first frame uses the library's normal transfer; afterward ui.cpp compares
it to a second 1024-byte last-sent buffer, one eight-pixel-high page at a time.
Each changed page gets a column/page-address window and one contiguous span
of data bytes. Unchanged pages send no pixel data. The code depends on
horizontal addressing mode and software SPI pins; if the display driver
changes, revisit this transfer path.

Frame requests are driven by time, view changes and status/mute changes,
rather than a display-wide reset. Clearing the RAM framebuffer is not the
same as clearing the physical OLED. Editing screens redraw on changes
instead of on every measurement frame.

## Maintenance

Keep hardware specifics in their owning module. Unit conversions belong in
calibration.cpp, timing and pins in config.hh, and the UI should not contain
calibration or alarm policy. Write a targeted test for a changed invariant
before relying on it; see [test/README.md](../test/README.md).
