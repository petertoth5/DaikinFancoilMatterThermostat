---
title: Enclosure design V3.0 (Fusion 360 export, 3MF + F3D)
type: source
sources: ["DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf", "DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d"]
updated: 2026-12-05
---

# Enclosure design V3.0 (3MF + F3D)

Raw: `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf` (86.5 KB) and `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d` (951.4 KB), added by the user 2026-12-05. Consumer: [[concepts/productization]] E (Enclosure).

**How the facts were obtained:** `datasheet-reader` report 2026-12-05 (relayed by the orchestrator): mesh analysis of the 3MF with Python stdlib scripts, renders viewed as images; the orchestrator re-computed both bounding boxes independently and viewed the 3MF thumbnail and one render (consistent). Labels used below: *(measured from mesh)*, *(from metadata)*, *(inferred)*. User statements of 2026-12-05 (AskUserQuestion, relayed by the orchestrator) are **not in raw** and are labelled *(user 2026-12-05)*.

## Files
- **3MF:** units mm, title "DaikinThermostatMatterModbusRTUBridgeCase_V3.0" only; **no** application, printer, material, layer or infill metadata *(from metadata)*. Writer probably Fusion 360 *(inferred: the thumbnail size is identical to the F3D `Previews/big.png`)*.
  - 2 closed-mesh objects: **"Box"** (686 triangles) and **"Lid"** (3504 triangles), placed assembled; no print orientation given *(from metadata / measured from mesh)*.
- **F3D:** a zip with zstd-compressed entries (method 93); unreadable with the installed tools. Only the entry names are readable (Fusion design segments, BREP blobs, previews). **No parameters extracted.** *(local inspection by `datasheet-reader`)*

## Box (sled) *(measured from mesh)*
- Bounding box 62.1 x 40.25 x 112 mm (x −31.05..31.05, y −5..35.25, z −2..110).
- Front plate 5 mm thick, 61 x 112 mm, solid. Floor 2 mm, solid. Side walls 5 mm. **Back and top open.**
- **Card slot** on each side wall: gap 1.75 mm wide x 3 mm deep, full height z 0..110, between ribs. 51 mm between the walls, 45 mm between the rib tips. The slot sits 15.25 mm from the front plate / 18.65 mm from the vent wall.
- Outer rails 2.4 mm wide, full height.
- Snap bump 0.55 mm on both sides at z 7.5..12.5.

## Lid (sleeve)
- Bounding box 71.8 x 45.65 x 115 mm; 5 mm side and back walls, 2 mm top; **open bottom and front** *(measured from mesh)*.
- Slides down over the Box *(direction inferred)* on tongues in the rails, 0.2 mm clearance per side; snap recess 0.4 mm deep, 0.15 mm interference while sliding *(measured from mesh)*.

## Assembled *(measured from mesh)*
- Outer 71.8 x 45.65 x 115 mm; inner space 51 (x) x 35.65 (y) x 111 (z) mm.

## Openings (all in the Lid) *(measured from mesh)*
- **Hex vent field** in the back wall: 91 hexagons, 6.0 mm across flats, total ≈ 2837 mm².
- **One rounded-square through-hole 15 x 15 mm** (r ≈ 4 mm) in the same wall, upper corner (x 12.86..27.86, z 88..103). Role: **USB-C "COM" power plug entry** *(user 2026-12-05)*.
- **Top slot 51 x 11 mm** (r 3 mm), ≈ 553 mm², above the rear side of the card slot. Role: **wire entry** (A/B lead and other wires) *(user 2026-12-05)*.

## Not present *(measured from mesh)*
Screw holes, bosses, standoffs, wall-mount holes, label recess, BOOT pin-hole, LED window, strain relief, A/B terminal opening, text.

## User statements 2026-12-05 (not in raw)
- Role: "This is the state of the art case for now. This will be iterated and refined in the future if needed." So V3.0 is the **current enclosure design**.
- The card slot holds a **carrier plate** carrying both the YD board and the MAX485-M. Plate ≈ 51 mm wide max, ≤ 1.75 mm thick *(inferred from the slot)*. Carrier design and material: **open**.
- The missing 027 features (label recess, BOOT pin-hole + text, LED window, strain relief, A/B terminal at the wall, wall-mount fixing) are planned for the next version.

## Board fit
**Cannot be decided.** The YD board outline and the MAX485-M dimensions are not in the wiki or raw (worksheet rows W1 / W2 in `docs/hardware/measurement-worksheet.md` are empty). Only the WROOM-1 module, 18 x 25.5 x 3.1 mm, is in raw (`ESP32-S3-DEV-N16R8-US_EN_10048120.pdf` p44 / printed p43, Fig. 8, per the `datasheet-reader` report; also [[sources/esp32-s3-wroom-1-datasheet]]). See [[entities/yd-esp32-s3-coreboard]], [[entities/max485]].

## Comparison with spec 027 and the plan
Recorded on [[concepts/productization]] E ("Case V3.0 vs 027").

## Repo copy and check report (2026-12-05; orchestrator-verified, *local inspection*, not in raw; ~~uncommitted~~ committed in 75f8358)
- `enclosure/v3.0/` holds **byte-identical copies** of both raw files (027 amendment A8, `product-dev`; orchestrator `cmp` OK). SHA-256: 3MF `537a61183857294e207f66ba33bf9c81da0af53d5f7bf7fe5b0eb59cf2e78fe5`, F3D `68bec66222a45abb338d92304d83d93178a147bd7540c0d2f8bc05cb44882787` (wiki-keeper `sha256sum` re-run: same). The raw originals stay in raw (D-P11).
- `enclosure/v3.0/README.md` (hashes, R1–R9 feature table, print settings / material `TBD (user)`) and `enclosure/v3.0/checks.txt` (check report); checked with `enclosure/tools/mesh_check.py` (stdlib 3MF check, 6 host tests OK).
- The tool's mesh results **match** this page (triangle counts, bboxes, closed meshes, COM hole, top slot, vents, card slot 1.75 mm). No conflict.
- Check report summary: see [[concepts/productization]] E ("V3.0 in the repo").

## Open questions
- ~~Does V3.0 (Fusion 360) replace the OpenSCAD plan **PD7** and the 027 deliverables (`enclosure/dmt-case.scad`, params, stl), or is a 027 amendment needed? (architect + user)~~ **Answered (user 2026-12-05, D-P10):** Fusion 360 replaces OpenSCAD (PD7 amended); the OpenSCAD deliverables are dropped; the user's exports go to `enclosure/v<X.Y>/` (D-P11; these raw originals stay in raw); V3.0 = fit-test prototype. Spec: `tasks/027` "Amendment 2026-12-05: user's Fusion case V3.0". See [[concepts/productization]] "Decisions D-P10–D-P13".
- Carrier plate ~~design~~ and material. **Designer answered (user 2026-12-05, D-P13):** the user designs it in Fusion as part of the next case version (needs W1 / W2). Material still open.
- Antenna end / orientation of the board in the slot. Still open; architect inference (not a fact): antenna end probably at the case **floor**, because the USB-C COM hole is at the upper corner and USB-C sits at the board end opposite the antenna *(inferred)*.
- Wall fixing, and which face goes to the wall. Still open; architect inference: if the Lid back wall faces the wall, the vents and the COM hole point into the wall; the Box front plate may be the better wall side *(inferred)*.
- Print material (no metadata). Still open.
- ~~Snap fit vs the E3 recommendation of two screws.~~ **Answered (user 2026-12-05, D-P12):** keep the snap fit; screws only if the fit test shows the lid comes loose.
- Fit vs the W1 / W2 measurements. Still open (worksheet empty).
- Parameters: the user could export the Fusion user parameters or a STEP file (the F3D is not readable here). STEP is optional per D-P11.
