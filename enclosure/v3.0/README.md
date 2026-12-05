# Case V3.0 (Fusion 360 export)

Audience: the case designer and whoever prints it. Index and rules: [enclosure README](../README.md).

V3.0 is a fit-test prototype: no label recess, BOOT pin-hole, LED window, strain relief or wall fixing (planned for the next version, user 2026-12-05). Status: `prototype`. Never mains inside (see the index).

Source tags used below: **WIKI** = [sources/case-v3-0-fusion](../../Knowledgebase/wiki/sources/case-v3-0-fusion.md) (mesh-measured); **A3** = [spec 027 amendment A3](../../tasks/027-enclosure.md); **USER** = user statement 2026-12-05 (not in raw); **TOOL** = `mesh_check.py` output below.

## Files
Byte copies of the originals in `Knowledgebase/raw/` (copied 2026-12-05; never edited).

| File | Size (bytes) | SHA-256 |
|---|---|---|
| `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf` | 88559 | `537a61183857294e207f66ba33bf9c81da0af53d5f7bf7fe5b0eb59cf2e78fe5` |
| `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d` | 974193 | `68bec66222a45abb338d92304d83d93178a147bd7540c0d2f8bc05cb44882787` |

Verify: `sha256sum enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.*`. The F3D cannot be read by the agent tools (zstd); only the 3MF is analysed (WIKI).

## Print
- Orientation, nozzle, layer height, infill, printer: `TBD (user)` (not given yet).
- Material of any existing print: `unknown` (the 3MF has no material data, WIKI). Use PETG or ASA. PLA only for a fit test.

## Feature table
Two parts, placed assembled in the 3MF (WIKI). Box = sled (front plate, floor, side walls, back and top open). Lid = sleeve (open bottom and front), slides over the Box *(direction inferred, WIKI)*.

| Item | V3.0 (source) | Role (source) |
|---|---|---|
| Outer size, assembled | 71.8 x 45.65 x 115 mm (WIKI, TOOL: Lid bbox) | |
| Inner space | 51 x 35.65 x 111 mm (WIKI) | |
| R1 card slot (both Box side walls) | gap 1.75 mm, 3 mm deep, 51 mm between walls, 45 mm between rib tips, 15.25 mm from the front plate (WIKI, TOOL: C15-C17) | holds the carrier plate with the YD board and the MAX485-M (USER); plate design: user, in Fusion, next version |
| R3 hex vent field, Lid back wall | 91 hexagons, 6.0 mm across flats, about 2837 mm2 (WIKI) | vents |
| R7 hole 15 x 15 mm, Lid back wall, upper corner | x 12.86..27.86, z 88..103 (WIKI, TOOL: C07, C08) | USB-C "COM" power plug entry (USER) |
| R7 top slot 51 x 11 mm | about 553 mm2 (WIKI); y 17..28, x -25.5..25.5 (TOOL: C11, C12) | wire entry for the A/B lead and other wires (USER) |
| R9 lid fastening | snap bump 0.55 mm on both Box sides at z 7.5..12.5, snap recess 0.4 mm (WIKI) | snap fit kept (user D-P12); two screws only if the P2 fit test shows the lid comes loose |
| R4 label recess, R5 BOOT pin-hole + text, R6 LED window | none (WIKI) | planned next version (USER) |
| R5 RST hole | none (WIKI) | correct: no RST hole by decision |
| R7 A/B pluggable terminal opening, strain relief | none; only the top slot (WIKI) | planned next version (USER) |
| Wall fixing, wall face | none (WIKI) | planned next version (USER); which face goes to the wall is open |
| R2 antenna end at a wall | not determinable from the model (WIKI, A3) | open |
| R8 mains | no mains feature (WIKI) | never mains inside |

## Check report
Rows with probes: [checks.txt](checks.txt) (each row has its requirement tag and source). Run from the repo root:

    python3 enclosure/tools/mesh_check.py enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf

Output:

```
file: enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf
object Box
  triangles: 686
  bbox mm: x -31.050..31.050  y -5.000..35.250  z -2.000..110.000
  size mm: 62.100 x 40.250 x 112.000
  closed mesh: yes
object Lid
  triangles: 3504
  bbox mm: x -35.900..35.900  y -5.000..40.650  z -2.000..113.000
  size mm: 71.800 x 45.650 x 115.000
  closed mesh: yes
```

Probe run (the 13 probes of C05-C17; "solid" detail lines omitted here, run the command to see them):

    python3 enclosure/tools/mesh_check.py enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf --probe 20.36,20,95,y --probe 20.36,20,87,y --probe 0,38,95,x --probe 20.36,38,50,z --probe 0,22.5,50,z --probe 0,30,50,z --probe 0,22.5,112,y --probe 25,22.5,112,x --probe 0,20,12.931,y --probe 0,20,5,y --probe=-24,10,50,y --probe 0,16,50,x --probe 0,14,50,x

```
probe x=20.36 y=20 z=95 axis=y
  Box: 2 crossings: -5.000, 0.000
  Lid: 0 crossings: none
probe x=20.36 y=20 z=87 axis=y
  Box: 2 crossings: -5.000, 0.000
  Lid: 2 crossings: 35.650, 40.650
probe x=0 y=38 z=95 axis=x
  Box: 0 crossings: none
  Lid: 12 crossings: -35.861, -27.000, -21.000, -19.000, -13.000, -11.000, -5.000, -3.000, 3.000, 12.864, 27.864, 35.861
probe x=20.36 y=38 z=50 axis=z
  Box: 0 crossings: none
  Lid: 14 crossings: -2.000, 16.603, 23.115, 30.459, 36.972, 44.316, 50.828, 58.172, 64.684, 72.028, 78.541, 88.000, 103.000, 113.000
probe x=0 y=22.5 z=50 axis=z
  Box: 2 crossings: -2.000, 0.000
  Lid: 0 crossings: none
probe x=0 y=30 z=50 axis=z
  Box: 2 crossings: -2.000, 0.000
  Lid: 2 crossings: 111.000, 113.000
probe x=0 y=22.5 z=112 axis=y
  Box: 0 crossings: none
  Lid: 4 crossings: -5.000, 17.000, 28.000, 40.650
probe x=25 y=22.5 z=112 axis=x
  Box: 0 crossings: none
  Lid: 4 crossings: -35.900, -25.500, 25.500, 35.900
probe x=0 y=20 z=12.931 axis=y
  Box: 2 crossings: -5.000, 0.000
  Lid: 0 crossings: none
probe x=0 y=20 z=5 axis=y
  Box: 2 crossings: -5.000, 0.000
  Lid: 2 crossings: 35.650, 40.650
probe x=-24 y=10 z=50 axis=y
  Box: 6 crossings: -5.000, 0.000, 13.250, 15.250, 17.000, 19.000
  Lid: 2 crossings: 35.650, 40.650
probe x=0 y=16 z=50 axis=x
  Box: 4 crossings: -30.500, -25.500, 25.500, 30.500
  Lid: 4 crossings: -35.900, -30.900, 30.900, 35.900
probe x=0 y=14 z=50 axis=x
  Box: 4 crossings: -30.500, -22.500, 22.500, 30.500
  Lid: 4 crossings: -35.900, -30.900, 30.900, 35.900
```

The probe coordinates were chosen from the mesh itself (hexagon centre z 12.931 at x 0 from a scan, COM hole centre x 20.36, z 95); they are not worksheet values.

Result per requirement (all numbers equal the WIKI values; no mismatch):

| Requirement | Result | Rows |
|---|---|---|
| Geometry: both bounding boxes, triangle counts, closed meshes | pass | C01-C04 |
| R7 USB-C COM entry present, 15 x 15 mm | pass | C05-C08 |
| R7 top wire slot present, 51 x 11 mm | pass | C09-C12 |
| R3 vent field present | pass | C13, C14 |
| R1 card-slot gap 1.75, 51 between walls, 45 between rib tips | pass (geometry only, no board fit) | C15-C17 |
| R1 board and module fit | cannot check (W1.1-W1.8, W2.1-W2.6 empty) | C20 |
| R2 antenna end at a wall | cannot check (W1.15, W1.9, W6.12, W11.8 empty) | C21 |
| R7 COM hole vs plug overmould | cannot check (W1.9, W10.1 empty) | C22 |
| R7 strain relief sizing | cannot check (W9, W10.1 empty) | C23 |
| RSSI with the lid closed | cannot check (W6.8 empty; P8 not run) | C24 |
| Material PETG or ASA | cannot check (P1 not run; no material data) | C25 |
| R9 lid snap fit | cannot check (P2 fit test not run) | C42 |
| R4 label recess | fail (missing in V3.0, planned next version) | C30 |
| R5 BOOT pin-hole + text | fail (missing in V3.0, planned next version) | C31 |
| R6 LED window | fail (missing in V3.0, planned next version) | C32 |
| R7 A/B pluggable terminal at the wall | fail (missing in V3.0, planned next version) | C33 |
| R7 strain relief | fail (missing in V3.0, planned next version) | C34 |
| Wall fixing / wall face | fail (missing in V3.0, planned next version) | C35 |
| R5 no RST hole | pass (WIKI; not probed) | C40 |
| R8 never mains inside | pass (rule, applies to every print) | C41 |

Verdict: V3.0 cannot be `accepted` (six `fail` rows by design). It can reach `fit-tested`.
