# Hardware and wiring

[Project overview](../README.md) · [Mechanical design](../design/README.md) ·
[Calibration](calibration.md)

## Components

| Part | Qty. | Function / notes |
| --- | ---: | --- |
| ESP32 development board (esp32dev target) | 1 | Sampling, height calculation, display and alarms |
| MPR121 breakout | 1 | Capacitive measurement on electrode ELE0 |
| Conductive rod and pipe | 1 each | Coaxial sensing geometry, electrically insulated as required |
| 0.96-inch, 128 × 64 SPI SSD1306 OLED | 1 | Local interface; verify the controller and module pinout |
| Red, green and blue LED | 1 each | Status indication |
| LED series resistor, 330 Ω nominal | 3 | Limit current; check actual LED forward voltage |
| Four-leg momentary push button | 1 | One-button interface |
| 10 kΩ pull-up resistor | 1 | Required on GPIO34 |
| Active buzzer | 1 | Warning; verify its voltage/current rating and polarity |
| Transistor driver and bias components | 1 set | Switch buzzer current without drawing it from the GPIO |
| Power supply and wiring | 1 set | USB initially; use common ground |
| Printed parts and fasteners | as required | Probe positioning and mounting; see [design](../design/README.md) |

The selected battery and regulator, driver part numbers, enclosure hardware
and module variants are not finalized in the repository.

## Full connection table

Disconnect power before changing the wiring. Use the current
[`config.hh`](../firmware/include/config.hh) as the source of truth.

| Device | Terminal | Connection |
| --- | --- | --- |
| MPR121 | VCC / GND | 3.3 V / GND (verify breakout rating) |
| | SDA | GPIO22 |
| | SCL | GPIO23 |
| | ADDR | GND, address 0x5A (if exposed) |
| | ELE0 | Probe sensing electrode |
| OLED | VCC / GND | 3.3 V / GND (verify module rating) |
| | D0 (clock) | GPIO13 |
| | D1 (data/MOSI) | GPIO21 |
| | RES | GPIO14 |
| | DC | GPIO18 |
| | CS | GPIO32 |
| Red LED | Anode through 330 Ω / cathode | GPIO25 / GND |
| Green LED | Anode through 330 Ω / cathode | GPIO27 / GND |
| Blue LED | Anode through 330 Ω / cathode | GPIO26 / GND |
| Push button | One terminal group | GND |
| | Other terminal group | GPIO34, pulled to 3.3 V via 10 kΩ |
| Buzzer driver | Control input | GPIO19 |
| | Ground / supply | Common GND / rated supply |

The GPIOs use 3.3 V logic. Do not apply 5 V to them. If an I2C breakout already
has pull-ups, verify that they pull SDA and SCL to 3.3 V. If there are no
pull-ups, add suitable resistors (4.7 kΩ is a typical starting point for a
short 3.3 V I2C bus). D0/D1 on this seven-pin OLED are **SPI** signals,
not the MPR121's I2C bus. No MISO connection is required.

### Probe

The MPR121 measures capacitance of an electrode with respect to its
electrical reference; it is not a two-terminal capacitance meter. Connect
the sensing electrode to ELE0 and use the return/reference arrangement
validated for the actual probe (commonly a grounded outer conductor for a
coaxial sensor). The repository does not contain a verified probe schematic,
so confirm the physical connections before changing them.

Prevent unintended conductive paths between electrodes: water may be
conductive, and insulation material, moisture ingress and air gaps affect the
response. Keep the electrode lead short, separated from OLED and buzzer
wiring, and mechanically fixed. Recalibrate after moving or replacing it.

### Button

A four-leg tactile switch normally has two internally connected terminal
groups. Verify groups with a continuity meter, since the orientation varies.

```text
3.3 V --- 10 kΩ ---+--- GPIO34
                   |
                push button
                   |
                  GND
```

Not pressed: HIGH. Pressed: LOW. GPIO34 is input-only and has no internal
pull-up on the original ESP32, so the external pull-up is essential. Firmware
uses a 50 ms debounce and 2 s hold; one tap is emitted on release.

### Buzzer

The software drives an active buzzer with digital HIGH/LOW. It does not
generate the audio-frequency waveform required by a passive piezo element.
A two-pin buzzer's case size or polarity label alone does not establish its
type or current rating.

For a typical low-side NPN or logic-level N-MOSFET driver:

```text
Rated buzzer supply --- buzzer (+)
                        buzzer (-) --- collector / drain
                                         |
GPIO19 --- drive/bias network --- base / gate
                                         |
                                  emitter / source --- GND
```

Connect the grounds together. Select the transistor and resistor(s) for the
actual buzzer current and 3.3 V control signal; use a gate/base pull-down as
appropriate to keep it off at startup. For an electromagnetic buzzer, add a
properly rated flyback diode across the load (cathode to positive supply).
Do not switch a buzzer directly from GPIO19 unless its datasheet confirms
compatibility with ESP32 GPIO voltage and current limits. Check any buzzer
module's input polarity; this firmware expects active HIGH.

## Power

Develop with the ESP32 board powered through USB. Keep the electronics dry,
use a current-limited supply for bench wiring and check rail voltages before
connecting modules.

Two series AA cells provide about 3 V nominal when alkaline (about 2.4 V for
NiMH). Their voltage changes over discharge and under load. A suitable
boost/buck-boost regulator must cover the actual cell voltage range, deliver
the ESP32's peak load plus OLED and buzzer demand, and maintain a stable
output. The MP1584, XL4015 and LM2596 modules are **buck regulators**, so
they cannot boost two AA cells to 3.3 V or 5 V.

A practical future topology is:

```text
AA cells in series -> power switch -> suitable regulator
                                      -> ESP32 and peripherals
```

Choose the output according to the exact board:
regulated 5 V for a verified 5 V/VIN input, or carefully regulated 3.3 V at
the 3V3 input only if the board permits bypassing its onboard regulator.
Do not connect external power and USB simultaneously unless the board's
power-path design explicitly supports it. Never charge primary AA cells.

Measure idle and alarm current, regulator efficiency, rail dips on an
oscilloscope if available, and runtime with representative batteries.
The current firmware does not implement battery monitoring, power-saving
sleep or battery charging.

## Bring-up and troubleshooting

1. Start with the ESP32 alone; verify serial at 115200 baud.
2. Connect MPR121, check address 0x5A and read ELE0 counts.
3. Connect the OLED using the table above. For an isolated test use the
   [OLED smoke sketch](../firmware/examples/oled_smoke/README.md).
4. Connect LEDs, button and buzzer driver. Check the button's idle and
   pressed voltages, then test warning behavior.
5. Add the mounted probe and validate using known physical heights.

| Symptom | Investigation |
| --- | --- |
| MPR fault or no height on serial | Check power, common GND, SDA/SCL order, pull-ups, address and ELE0 |
| Counts near 0 or 1023 / no sensitivity | Check electrode isolation, wiring and configuration; read the [calibration guide](calibration.md) |
| Blank OLED | Verify SSD1306 SPI controller, power, reset, CS, DC and especially MOSI on GPIO21 |
| Button always pressed / ignored | Verify the two contact groups, external pull-up and GPIO34 wiring |
| Buzzer silent | Verify active type, polarity, supply, driver and mute state |
| Upload errors / resets | Check USB cable, board/port, boot mode, supply droop and attached loads |
| Height changes when buzzer sounds | Check supply decoupling, return routing and electrode lead coupling |

Never troubleshoot wet wiring under power. For the full functional acceptance
procedure see [firmware tests](../firmware/test/README.md).
