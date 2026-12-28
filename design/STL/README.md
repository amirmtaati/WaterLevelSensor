# STL exports

[Mechanical design](../README.md) · [Project overview](../../README.md)

These are the existing binary STL mesh exports. The table lists the
bounding-box extents in stored coordinate axes (X × Y × Z) and facet counts
read directly from the mesh files. STL is unitless; the intended units from
the FreeCAD model are millimeters. Check scale in the slicer.

| File | Extents (mm) | Facets | Notes |
| --- | --- | ---: | --- |
| [waterLevelSensor-LCap.stl](waterLevelSensor-LCap.stl) | 24.3 × 24.3 × 15 | 3,198 | Lower cap candidate |
| [waterLevelSensor-UCap.stl.stl](waterLevelSensor-UCap.stl.stl) | 24.3 × 42.147 × 10 | 3,736 | Upper cap candidate |
| [waterLevelSensor-Plate.stl](waterLevelSensor-Plate.stl) | 155 × 120 × 10 | 16,962 | Plate export candidate A |
| [waterLevelSensor-Plate.stl.stl](waterLevelSensor-Plate.stl.stl) | 155 × 120 × 10 | 3,966 | Plate export candidate B |

The two plate exports are distinct files with identical outer extents.
Facet count alone cannot establish which contains the most recent geometry.
Compare both against the master CAD's Plate body before printing; do not
print both blindly or overwrite the original meshes. Double extensions are
kept to match the existing file names.

## Before fabrication

1. Open the latest intended CAD model and compare the STL visually in a
   slicer. Check scale, mounting holes, mating clearances and orientation.
2. Run a mesh check for manifoldness and verify that the slicer does not
   omit intended wall features. The extents above are not a mesh-quality or
   dimensional-fit certification.
3. Print a fit coupon or cap first; measure against the actual tube and rod.
4. Select material, layer height, wall count, infill and supports based on
   the part and service conditions. No validated print profile exists here.
5. Record any modified dimensions and export under a clear revision name.
   Keep the master FreeCAD document as the editable source of truth.

A printed part is not proof of waterproofing or electrical insulation.
Test the completed assembly mechanically and electrically before wet use.
