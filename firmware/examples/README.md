# Diagnostic examples

[Firmware guide](../README.md)

| Example | Purpose |
| --- | --- |
| [oled_smoke](oled_smoke/README.md) | Minimal standalone SSD1306 test: display "Hello!" and "ESP32" |

Examples are not compiled by the default esp32dev environment, which builds
the source under src/. Isolate a diagnostic sketch in a temporary project
rather than copying its setup()/loop() alongside the production main.cpp.

For a failed MPR121 measurement, use the production ELE0 view and the
[hardware and calibration guides](../../docs/README.md).
