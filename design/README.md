# Mechanical design

[Project overview](../README.md) · [STL print candidates](STL/README.md) ·
[Hardware](../docs/hardware.md)

This directory contains the parametric FreeCAD model of the coaxial
capacitive probe and related mounting parts. The CAD describes geometry;
it is not a validated electrical schematic or waterproof enclosure.

## Files

| File | Contents |
| --- | --- |
| [waterLevelSensor.FCStd](waterLevelSensor.FCStd) | Master parametric model; spreadsheet, rod, tube, upper and lower caps, mounting plate and cap TechDraw pages |
| [waterLevelSensorAssembly.FCStd](waterLevelSensorAssembly.FCStd) | Assembly links for tube, caps and rod |
| [STL/](STL/README.md) | Mesh exports for potential fabrication |

Both FreeCAD documents were saved by a FreeCAD 1.1 development build
(recorded version 1.1R44987). Use a compatible FreeCAD release with Part
Design, Spreadsheet, TechDraw and Assembly support; older versions may not
resolve all features.

## Existing nominal parameters

The master model's embedded Spreadsheet defines these values. They are
design dimensions in mm, not measurements of the assembled prototype:

| Spreadsheet cell | Alias | Value |
| --- | --- | ---: |
| B1 | length | 300 |
| B2 | OD | 21.3 |
| B3 | ID | 15.7 |
| B4 | Thickness | 2.9 |
| B5 | RodDiam | 4 |

Check the wall dimensions against the actual pipe. The nominal radial wall
computed from OD and ID is (21.3 − 15.7)/2 = 2.8 mm, while the stored
Thickness value is 2.9 mm. Do not silently change either parameter without
checking which features use it and measuring the physical stock.

The 300 mm model length does not establish a 30 cm calibrated range. The
current measurement references extend to 20 cm.

## Editing workflow

1. Keep both FCStd files together. Open the master model first and inspect
   the Spreadsheet and the Part Design bodies: InnerRod, Tube, UCap, LCap
   and Plate.
2. Measure actual rod, pipe and any mounting hardware using calipers.
   Change spreadsheet parameters and relevant sketches deliberately.
3. Recompute the master and check for failed features, interference,
   thin walls and fit clearances. Inspect the upper/lower-cap TechDraw pages.
4. Open the assembly, resolve invalid links/joints and verify alignment.
5. Export the intended final printable bodies to STL. Check the slicer
   dimensions in millimeters and keep one clearly named export per revision.
6. Test dimensional coupons and a small fit sample before a complete print.
   Update the calibration record if the probe geometry or placement changes.

## Known design issues

Inspection of the saved FCStd metadata revealed three invalid assembly joints:
`Fixed` and `Fixed001` report broken Reference1 links; `Fixed004` reports
an invalid shape reference (`?Edge1`). The linked source bodies reference
the master model. Open both documents together, recompute and reselect
the intended mating references as necessary. The assembly has not been
repaired or recomputed as part of the documentation update.

There are two different plate STL exports; their bounding boxes match but
mesh contents differ. Their revision ordering and printed suitability are
not established. See the [STL inventory](STL/README.md). Do not assume
a doubled extension marks the latest version.

## Mechanical and enclosure checklist

- Keep the pipe and rod concentric and the sensing electrode insulated as
  required. Verify the liquid can reach the intended sensing region and
  displaced air can escape.
- Keep the probe mounting position and reference plane repeatable. The
  installed rod changes displaced volume and water height.
- Keep the ESP32, MPR121, battery and connections out of the liquid; implement
  strain relief and appropriate water ingress protection.
- Plan verified openings/clearances for the OLED, button, LEDs, buzzer,
  power switch, USB/programming access, battery holder and service fasteners.
- Choose material for the real exposure, temperature and mechanical loads.
  FDM prints are not inherently watertight. Validate any seal or insulation
  separately before installing electronics.
- Inspect prototype fit and repeat calibration after mechanical changes.

The files here do not yet establish a validated enclosure, print profile,
IP rating or production-ready assembly.
