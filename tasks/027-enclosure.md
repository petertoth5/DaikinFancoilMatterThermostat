# 027 Production P5: ~~parametric enclosure (OpenSCAD)~~ enclosure (user's Fusion 360 case; see "Amendment 2026-12-05")

Status: **approved 2026-11-30** (user; decisions E1-E3 answered, see the end), **clarified 2026-12-01** (user D-P1, D-P2, D-P5; no scope change), **amended 2026-12-05** (user Q1-Q4, all as recommended: Fusion 360 case V3.0 replaces OpenSCAD; see the amendment at the end, which overrides struck-through text above it). The work list in A8 may start now; **027 done** stays gated (below). It implements phase P5 of the productization plan (wiki `concepts/productization` A, E, G; PD7, PD11, PD13; user, 2026-11-30). Implementation waits for the gate below (skeleton exception unchanged).

**Gate: closed.** It opens after both of these:
- 026 (P4) is final, with the measurement worksheet filled and recorded in the wiki;
- the hw-power **location** has been decided (node-power-supply "Decisions").

**Clarified 2026-12-01 (user D-P1, D-P5):**
- The hw-power **location** is decided by D-P1: **option 4**, a printed surface case next to or below the EKWHCTRL1 panel. This gate item is therefore met (the wiki record by `wiki-keeper` follows).
- The gate is now only: 026 final, with the measurement worksheet filled and recorded in the wiki, **including the 2026-12-01 amendment rows required for option 4: W6.12, W11.1, W11.4-W11.9**.
- The hw-power **supply option is not a gate** (D-P5). Until it is chosen, the power-cable entry (req 7) stays a parameter with the default USB-C "COM".

~~If the decided location is the panel's own wall box, or a box that already has its own cover (location (a) or (b) with option B), this case may not be needed in its current form. **The architect re-checks the scope at the gate before implementation.**~~
*(Clarified 2026-12-01, user D-P1: this caveat no longer applies. The location is option 4, a surface case next to / below the panel, not a wall box. The 027 scope is unchanged; no scope re-check at the gate is needed.)*

~~One exception: the parametric skeleton (module structure, parameter files with `TBD` asserts) may be drafted before the gate. It must not render until the measurements exist (acceptance 2).~~
*(Superseded 2026-12-05, Q1: no OpenSCAD skeleton. The pre-gate work is the A8 list in the amendment.)*

**Implementer:** `product-dev` (PD13; agent created by the orchestrator 2026-11-30). **Model: sonnet.** ~~Parametric OpenSCAD with variant parameter files and assert-driven TBD handling is design work. It is not mechanical.~~ *(Superseded 2026-12-05, Q1: the user does all CAD in Fusion; `product-dev` scope and model reason: amendment A7 / A8.)*

**Review:**
- No `firmware-reviewer`: no firmware and no wiring change.
- The orchestrator checks the parameter values against the wiki (worksheet values recorded by `wiki-keeper`).
- The user runs the print and fit acceptance (section "Print and test acceptance").

**Fact rule:**
- Every dimension comes from the wiki (the user's worksheet measurements, once recorded) or is a derived clearance stated as a design choice ~~in the params file~~ *(in the check report; amendment A1)*.
- No dimension is guessed from product photos or external drawings.
- ~~Unknowns stay `undef` with an `assert` that names the worksheet row.~~ *(Superseded 2026-12-05, Q1: unknowns are reported as `cannot check (W<row> empty)`; amendment A1.)*
- ~~**OpenSCAD** is a user-approved host tool for CAD only (PD7, *external*). It is not an IDF component.~~ *(Superseded 2026-12-05, Q1, PD7 amended: **Fusion 360** (user's tool, *external*) is the CAD tool; agents use only `enclosure/tools/mesh_check.py`, Python stdlib. Neither is an IDF component.)*
- The fact rule binds agents only. The user's own design values in Fusion need no source (amendment A1).

## Goal
~~One parametric case source plus one parameter file per board + module combination, so that:~~
- ~~a new board or module is one new params file;~~
- the case meets the wiki E requirements;
- ~~STLs are produced reproducibly for printing.~~

*(Amended 2026-12-05, Q1 / Q2: the user's Fusion case, released per version in `enclosure/v<X.Y>/`; a new board = one new carrier plate, the case stays shared while the board fits the slot; agents check each version (A5). Amendment A1 / A2.)*

## Files allowed to change (all new)
- ~~`enclosure/dmt-case.scad`: geometry only. It includes a params file chosen with `-D params="..."` or one `include` line (E1).~~
- ~~`enclosure/params/yd-esp32-s3-n16r8-max485m.scad`: the current build.~~
- ~~`enclosure/params/yd-esp32-s3-n16r8-max3485.scad`: the module values stay `undef` until the module is chosen.~~
- `enclosure/README.md`:
  - ~~render commands;~~
  - print settings (PETG or ASA, not PLA, wiki E);
  - the "never mains inside" rule;
  - ~~how to add a variant;~~
  - the acceptance steps below.
- ~~`enclosure/stl/<params-name>-{base,lid}.stl`: generated, committed per E2.~~

~~Nothing outside `enclosure/`.~~

*(Superseded 2026-12-05, Q1 / Q2: the allowed files are listed in amendment A8; they include the A6 docs outside `enclosure/`.)*

## Wiki pages relied on
- `concepts/productization`: E (requirements), D (no soldering, pluggable A/B terminal at the wall), B (BOOT hazard, label), PD7, PD11.
- `concepts/node-power-supply`:
  - heat ≈ 1 W *(inferred)*;
  - PCB antenna away from metal and mains;
  - RSSI target;
  - separation of mains and SELV;
  - Gaps 12 / 14 / 16.
- `entities/yd-esp32-s3-coreboard`: COM / USB connectors, BOOT / RST, PWR LED, RGB LED. Positions come from the worksheet.
- `entities/esp32-s3-wroom-1`: PCB antenna; temperature −40…65 °C.
- `entities/max485`: module outline from the worksheet.
- Task 026 worksheet rows W1-W8. Task 024 label size (W7). Since 2026-12-01 (option 4) also W6.12, W11.1, W11.4-W11.9.
- Context only (added 2026-12-01):
  - `sources/n420250a-installation-manual`: how the EKWHCTRL1 panel is mounted; the manual gives **no dimensions**; p4 forbids modifying the unit.
  - `sources/ekwhctrl1-panel-photos-2026-11-28`: panel and cable-entry context. Values read from photos are **not measurements** and never fill a params value.

## Requirements (normative; from wiki E unless marked)
1. The board and module sit on standoffs or in clips, without glue or soldering (wiki D). The method is chosen from the measured holes (worksheet W1 / W2).
2. The **antenna end of the board at a wall**, with no metal and no supply inside the antenna keep-out. The keep-out size is a parameter *(design choice, external module guidance not in the wiki: `TBD`)*.
3. **Vents** for about 1 W *(inferred, node-power-supply)*. Slot count and size are parameters.
4. **Label recess ≥ 25 × 25 mm** (wiki E). The exact size equals the 024 printed label plus a clearance parameter.
5. **BOOT pin-hole:**
   - a recessed hole, so that BOOT cannot be pressed by accident and needs a pin;
   - next to it, an embossed or engraved short text, `TBD wording (025 user guide)`, e.g. "only while running" *(the hazard: wiki B)*.
   - RST: no access hole, unless the user decides otherwise (E3).
6. **LED window** over the PWR LED (and the RGB LED if the user wants it; the firmware does not use it).
7. **Cable entries + strain relief:**
   - USB-C COM, or the decided power input `TBD (hw-power)`; default USB-C COM until the supply option is chosen (D-P5, 2026-12-01);
   - the pluggable 2-pole A / B terminal at the case wall (wiki D);
   - each with a clearance parameter.
   - **Constraint (2026-12-01):** the A / B lead goes into the EKWHCTRL1 panel only through the panel's existing cable entries, as recorded in worksheet W11.4 / W11.9. No drilling or other modification of the Daikin housing (manual N420250A-06 p4 forbids modification, `sources/n420250a-installation-manual`). This is a routing constraint, not a dimension; the case geometry takes no value from it.
8. **Never mains inside the printed case** (not flame-rated, wiki E). The params file has no mains-supply option. A supply with mains terminals (hw-power option A) goes in its own rated enclosure.
9. **Lid:** screws or a snap fit. Opening it must not require pulling the A / B terminal (E3).
10. ~~Every dimension parameter without a measured value is `undef` and is guarded by `assert(!is_undef(x), "TBD: worksheet <row> <what>")`.~~ *(Amended 2026-12-05, Q1: every requirement row in the version's check report is `pass`, `fail` or `cannot check (W<row> empty)`; amendment A1 / A5.)*

## Acceptance checks
*(Checks 1-5 superseded 2026-12-05, Q1: replaced by amendment A4 / A5 / A8.)*

1. ~~`openscad -o <scratch>/x.stl -D 'params="yd-esp32-s3-n16r8-max485m"' enclosure/dmt-case.scad` (or the E1 equivalent) renders base and lid without warnings, using the measured values.~~
2. ~~With a params file that still has `undef` values (the MAX3485 file before its module is chosen), rendering **fails** with assert messages that name each worksheet row.~~
3. ~~The README commands reproduce the committed STLs. The orchestrator compares sizes or hashes after a fresh render.~~
4. ~~Every number in the params files is either a measured value with its worksheet row ID in a comment, or a clearance or design choice labelled as such.~~
5. ~~Lint-like check: the `.scad` files contain no hard-coded dimension outside the params files, apart from 0 and mathematical constants (orchestrator grep for numeric literals in `dmt-case.scad`; each hit justified).~~

## Print and test acceptance (user; all with the node **unpowered** and A/B disconnected, except P7 / P8)
*Note 2026-12-01: P-steps unchanged. No thermal pre-test, no P10 (user D-P2).*

- P1. Print the base and lid in PETG or ASA. Record the material, nozzle, layer height and printer.
- P2. Fit: the board and module seat without force; the standoffs or clips hold; the lid closes.
- P3. Access:
  - a USB-C plug (or the decided power plug) seats fully;
  - the A / B pluggable terminal mates and unmates from outside;
  - the BOOT pin reaches the button through the pin-hole and clicks;
  - the PWR LED is visible through the window.
- P4. Label: the printed 024 label fits the recess. Its QR scans with the phone in the case (camera only, no commissioning).
- P5. Strain relief: a gentle pull on each cable does not move the connector on the board.
- P6. No conductive part touches another (visual check, lid closed and opened).
- P7. **Powered, A/B still disconnected:** USB power. The node boots (console or the controller shows it online). After 1 h with the lid closed the case is not more than warm to the touch. Optional thermometer reading.
- P8. **RSSI with the lid closed** at the planned location: better than about -70 dBm (target, wiki E). Read the RSSI with the phone method of 022 S.1, or from the router at the location. If it is worse, record it and decide with the user.
- P9. Record all results, photos (open / closed / label) and the params file name. The orchestrator relays them to `wiki-keeper`.
- **Stop:** a part must be forced in; any exposed conductor; P8 is clearly below the target; the case gets more than warm in P7.

## Out of scope
- Mains enclosures or supply mounting (hw-power).
- Wall-box inserts and cover plates (re-check at the gate).
- Flame-rated materials or certification (wiki Goal: not certified).
- Firmware, wiring and BOM changes (026). *(Exception 2026-12-05: the BOM case row and the new carrier-plate row, amendment A6 / A8.)*

## Decisions (answered by the user 2026-11-30)
- **E1-E3 (user, 2026-11-30):** recommended defaults as written below. ~~E1: `params` string via `-D` plus one `include` switch. E2: STLs in git per params file.~~ E3: BOOT pin-hole only, no RST hole; ~~lid with two screws (screw size `TBD`, the user's stock)~~.
  - *(Amended 2026-12-05: E1 / E2 superseded by Q1 / Q2 (no OpenSCAD, no generated STLs; the user's 3MF is the print file). E3 lid superseded by Q3: keep the V3.0 snap fit; two screws only if the P2 fit test shows the lid comes loose. The BOOT pin-hole / no-RST part of E3 stands.)*

The option texts below are kept as the record of what was offered.

- **E1. Variant selection.** **Recommended:** a `params` string passed with `-D`, plus one `include` switch inside `dmt-case.scad`. One command per variant, and no file editing to switch. Alternative: a copy of `dmt-case.scad` per variant (duplicated geometry).
- **E2. STLs in git.** **Recommended:** yes, per params file, so that the user can print without OpenSCAD. This matches PD8 for firmware bins. Alternative: STLs built locally only.
- **E3. Access holes.**
  - **Recommended:** BOOT pin-hole only, as in wiki E. No RST hole: a held RST on a wired bus is forbidden by the hard rules, and a power-cycle does the same job.
  - ~~Lid fastening: **recommended** two screws *(the screw size goes in the params file; TBD by the user's stock)*. Alternative: a snap fit.~~ *(Superseded 2026-12-05, Q3: snap fit; see the amendment.)*

## Amendment 2026-12-05: user's Fusion case V3.0 (approved by the user 2026-12-05)

Architect proposal, **approved by the user 2026-12-05** (Q1-Q4 all as recommended; AskUserQuestion, relayed by the orchestrator). Where this amendment and the text above differ, this amendment wins; the superseded text above is struck through with a pointer here. Facts: wiki `sources/case-v3-0-fusion` (mesh-measured), `concepts/productization` E (table "Case V3.0 vs 027"); user statements 2026-12-05 (not in raw): V3.0 "is the state of the art case for now. This will be iterated and refined in the future if needed."; 15 x 15 mm hole = USB-C COM entry; 51 x 11 mm top slot = wire entry; the card slot holds a carrier plate with the YD board and the MAX485-M; the missing 027 features are planned for the next version. The F3D is unreadable here (zstd); only the 3MF mesh can be analysed. Print material unknown.

### A1. Tooling and source of truth
- **(a) Recommended: Fusion 360 replaces OpenSCAD (PD7 amended).** The user owns and iterates the CAD. The repo stores the user's exports per version (3MF required, F3D as the editable original, STEP optional) plus a markdown feature table. Agents check each version against R1-R10 and the worksheet and write only the check report and the docs. Reason: the user already iterates in Fusion; agents cannot edit Fusion anyway; one tool, no translation step ("keep it simple"); a 3MF mesh is enough for agent checks (shown by `datasheet-reader` on V3.0).
- (b) Keep OpenSCAD: `product-dev` rebuilds V3.0 parametrically. Reproducible text source and agent-editable, but it duplicates the user's work and every user change in Fusion must be re-ported. Not recommended.
- (c) Hybrid: the user keeps the case in Fusion; `product-dev` makes only the per-variant carrier plate in OpenSCAD from W1 / W2. Useful if plate variants multiply (MAX3485); today there is one variant. Kept as the fallback for the carrier plate (Q4).
- **Effect of (a) on this spec:** deliverables `dmt-case.scad`, `params/*.scad`, `stl/` and acceptance checks 1-5 are replaced by A2 / A5. R10 (`undef` + `assert`) becomes: every requirement row in the check report is `pass`, `fail` or `cannot check (W<row> empty)`. The fact rule stays for agents (no guessed dimensions); the user's own design values need no source. "New board = one params file" becomes "new board = one carrier plate"; the case stays shared while the board fits the slot.

### A2. Where files live
- **Recommended:**
  - `Knowledgebase/raw/` keeps the V3.0 originals unchanged (already captured, read-only, never deleted).
  - Case releases go to `enclosure/v<X.Y>/` with the user's original file names (traceable to raw; e.g. `enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf` + `.f3d`). For V3.0, `product-dev` copies the two raw files byte-identically (SHA-256 in the README). From the next version the user puts the exports **directly** into `enclosure/v<X.Y>/`; raw only if the user wants a wiki capture.
  - Version numbers = the user's Fusion numbers (V3.0, V3.1, V4.0); independent of firmware versions.
  - `enclosure/README.md` (index): current version, print settings (PETG or ASA, not PLA), the "never mains inside" rule, acceptance steps, version list with status (prototype / fit-tested / accepted).
  - `enclosure/v<X.Y>/README.md`: feature table (R1-R9 -> present / missing, role of each opening), print orientation and settings as given by the user, SHA-256 of each export, the check report (A5).
  - `enclosure/tools/mesh_check.py` (+ test): A5.
- **Agents may write** only the README files, the check report and `enclosure/tools/`. Agents never modify, re-export or rename the user's CAD files.
- Alternative: keep releases only in raw/. Rejected: raw is source material, not a deliverable folder, and agents cannot add READMEs there.

### A3. 027 requirements vs V3.0 and the next version
"Next version" = user work in Fusion. Rows marked *(inferred)* are architect reasoning from the mesh, not facts.

| Item | V3.0 | Next version needs | Depends on |
|---|---|---|---|
| R1 carrier plate (new part) | card slot 1.75 mm gap, 3 mm deep, 51 mm wall-to-wall, 45 mm rib tips; no plate | plate ≤ 1.75 mm minus clearance, width 45..51 mm, length ≤ 110 mm; board + module holes; standoffs or clips; parts on one face must clear 15.25 mm (front side) or 18.65 mm (vent side) | W1.1-W1.8, W1.4 / W1.5, W2.1-W2.6; designer: Q4 |
| R2 antenna end at a wall | not determinable | USB-C COM is at the opposite end of the board from the antenna (W1.1 wording) and the COM hole is at the upper corner, so the antenna end is at the **floor** *(inferred)*; keep wall screws and metal out of that end | W1.15, W1.9, W6.12, W11.8 |
| R3 vents | hex field ≈ 2837 mm² + top slot | keep; no area criterion in the wiki, P7 decides | P7 |
| R4 label recess ≥ 25 x 25 | none | recess = 24 label + clearance; the 024 template label is 25 x 25 mm (`production/labels/label-template.svg`, local inspection); on the face that is visible after mounting | W7.1 (one printed label measured) |
| R5 BOOT pin-hole + text; no RST hole | none; no RST hole | pin-hole over BOOT through the outer wall, text `TBD wording (025)` | W1.11 + carrier geometry |
| R6 LED window | none | window over the PWR LED | W1.13 (+ W1.14 if wanted) |
| R7 USB-C COM entry | 15 x 15 mm hole (lid back wall) | check against the plug overmould | W1.9, W10.1 |
| R7 A/B terminal at the wall | top wire slot only | pluggable 2-pole terminal fixed in the **Box** (sled), so the lid lifts off without pulling it (R9) *(inferred: the lid slides over the Box)* | W9.1-W9.3, W2.7 |
| R7 strain relief | none | for the A/B lead and the USB cable | W9, W10.1 |
| R8 never mains inside | no mains feature | unchanged hard rule | — |
| R9 / E3 lid | snap fit (0.55 mm bump) | snap allowed by R9; E3 recommended screws -> Q3 | P2 fit test; W10.2 only if screws |
| Wall fixing / wall face | none | holes or keyholes; decide which face goes to the wall. If the back goes to the wall, the vents and the COM hole face the wall *(inferred)*; the Box front plate as the wall plate is an option | W6.12, W11.1, W11.8 |
| Material | unknown | PETG or ASA recorded in the version README; a PLA print is fit-test only | P1 |
| RSSI lid closed | not tested | better than about -70 dBm at the planned spot | P8, W6.8 |
| MAX3485 variant | — | own carrier plate if needed; case unchanged while it fits | W3 |

### A4. Gate and acceptance
- **Recommended:** the D-P5 gate (filled worksheet) stays the gate for **027 done** = one case version accepted. It does not block the user's design work or prototype prints.
- **Now, without measurements (no gate):** copy V3.0 into `enclosure/v3.0/`, write the READMEs, build `mesh_check.py`, run it on V3.0 (A5), update the docs (A6). The check report says `cannot check (W<row> empty)` where values are missing.
- **Per version after the worksheet rows it needs are filled:** run A5 against the worksheet values; then the user runs P1-P9 unchanged (fit test, access, label, strain relief, no exposed conductors, 1 h powered with the lid closed, RSSI lid closed, record). A version is **accepted** when the A5 report has no `fail` and P1-P9 pass. V3.0 can only be a fit-test prototype (R4-R7 are missing by design).
- Unverified until tested: board fit, antenna end, RSSI with the lid closed, heat with ≈ 1 W *(inferred)*, the material of any existing print.

### A5. Verification per case version (minimal)
- `enclosure/tools/mesh_check.py`, Python stdlib only (zipfile + xml): reads a 3MF; per object prints the bounding box, the triangle count and a closed-mesh check (every edge shared by exactly two triangles); `--probe x,y,z,axis` lists the wall crossings along a line (gives wall thickness, and hole present / absent at a point).
- `enclosure/v<X.Y>/checks.txt`: the probes for that version, each tagged with the requirement and the worksheet row it uses; `product-dev` writes it once the rows are filled. Output -> the check report in the version README.
- Host test: a tiny synthetic 3MF (a hollow cube with one hole) built by the test itself, verifying the bounding box, the closed-mesh check and one probe through the hole and one through a wall.
- Not in scope: slicing, collision simulation, reading F3D / STEP.

### A6. Docs impact (standing rule: same step and commit)
- With the V3.0 copy (now): cookbook step 4 "Case" -> "Print `enclosure/v3.0` (prototype; no label recess, BOOT hole, LED window, strain relief or wall fixing yet): [enclosure README](../enclosure/README.md)"; `docs/hardware/BOM.md` line 49 and the 5.1 "Case" row -> "Case V3.0 (user Fusion design, `enclosure/v3.0`), PETG or ASA"; a new BOM row "Carrier plate: TBD (next case version)". Cookbook open-items line updated.
- When the next version adds the label recess: cookbook step 8 "Size" -> the recess size; `TBD (027)` removed there. The label template comment "final size TBD (task 027)" is `product-dev`'s to update in the same commit.
- When a version is accepted: the cookbook names that version; installer guide gets the wall fixing and cable routing.
- `docs/hardware/README.md` does not exist (local inspection); none is proposed. The BOM and `enclosure/README.md` cover it.

### A7. Implementer split
- **User:** all CAD in Fusion (case, and the carrier plate if Q4 = yes), exports, prints, worksheet rows, P1-P9.
- **`product-dev`, sonnet:** A2 copy + READMEs, `mesh_check.py` + test, check reports, A6 docs. Sonnet: small but needs judgement on the mesh maths and the docs rule. A later docs-only refresh per version may use haiku.
- **`datasheet-reader`:** only when the user adds a case version to raw for a wiki capture (as for V3.0).
- **Orchestrator:** checks every checks.txt value against the wiki worksheet record, verifies the SHA-256 copies, relays results to `wiki-keeper`.
- **Review:** no `firmware-reviewer` (no firmware, bus or wiring change). If a version changes the A/B terminal wiring or the module's bus-side connection, that part goes through 026 and `firmware-reviewer`.

### A8. May start now: `product-dev` work list (not gated)
**Implementer:** `product-dev`, **model sonnet** (A7). One pass, one commit per item or one commit for A8.1-A8.3 together; docs in the same commit as the change they describe (standing rule). Nothing here needs worksheet values.

**Allowed files (only these):**
- `enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf` and `enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d` (byte copies of the raw files; never edited, re-exported or renamed);
- `enclosure/README.md`, `enclosure/v3.0/README.md`, `enclosure/v3.0/checks.txt`;
- `enclosure/tools/mesh_check.py`, `enclosure/tools/test_mesh_check.py`;
- `docs/cookbook.md` (step 4 item 3 "Case" and the "Open items" line only);
- `docs/hardware/BOM.md` (line 49 "Enclosure", the 5.1 "Case" row, one new 5.1 row "Carrier plate" only).

Not allowed: anything in `Knowledgebase/` (raw read-only; wiki is `wiki-keeper`'s), the 024 label template, the installer / user guides, the worksheet, firmware, wiring files.

**A8.1 Release copy of V3.0 (A2).**
- Copy the two raw files byte-identically to `enclosure/v3.0/`.
- Acceptance: `sha256sum` of each copy equals that of its `Knowledgebase/raw/` original; both hashes are recorded in `enclosure/v3.0/README.md`; `git status` shows `Knowledgebase/raw/` unchanged.

**A8.2 READMEs (A2).**
- `enclosure/README.md`: current version (V3.0, status `prototype`); version list with status (prototype / fit-tested / accepted); print settings: PETG or ASA, not PLA (a PLA print is fit-test only); the "never mains inside the printed case" rule; the acceptance steps (A4: A5 report without `fail` + P1-P9); how the user adds a version (exports straight into `enclosure/v<X.Y>/`, 3MF required, F3D editable original, STEP optional, original file names); agents never modify the CAD files.
- `enclosure/v3.0/README.md`: file list with SHA-256; feature table R1-R9 + wall fixing + material (from the A3 "V3.0" column; role of each opening as stated by the user 2026-12-05); print orientation and settings `TBD (user)` (not given yet); material of any existing print `unknown`; the A8.3 check report; the line "V3.0 is a fit-test prototype: no label recess, BOOT pin-hole, LED window, strain relief or wall fixing (planned for the next version, user 2026-12-05)".
- Acceptance: every number in both READMEs traces to `sources/case-v3-0-fusion`, the A3 table, a user statement of 2026-12-05 or the mesh_check output, and says which; relative links resolve; no emojis.

**A8.3 Mesh check tool + V3.0 check report (A5).**
- `enclosure/tools/mesh_check.py`: Python 3 stdlib only (`zipfile`, `xml.etree`, `argparse`, `math`); CLI `python3 enclosure/tools/mesh_check.py <file.3mf> [--probe x,y,z,axis ...]`; per object: name, bounding box (mm, applying the 3MF unit and build-item transforms), triangle count, closed-mesh result (every edge shared by exactly two triangles); `--probe` prints the ordered wall crossings along the line through (x,y,z) parallel to `axis` (x|y|z). Non-zero exit on an unreadable file or bad arguments; no network, no third-party packages.
- `enclosure/tools/test_mesh_check.py`: `unittest`; builds a synthetic 3MF in a temp dir (hollow cube with one through-hole); asserts the bounding box, closed mesh = true (and false after one triangle is removed), one probe through the hole (no crossing at the holed wall) and one through a solid wall (two crossings, wall thickness equals the built value).
- `enclosure/v3.0/checks.txt`: one line per probe or check, each tagged with the requirement (R1-R9, wall fixing) and its source (`sources/case-v3-0-fusion` figure, user statement 2026-12-05, or `W<row>`). For V3.0 only checks that need **no** worksheet value: object bounding boxes, closed mesh, COM hole present (R7), top wire slot present (R7), vent field present (R3), card-slot gap (R1). Rows that need worksheet values are listed as `cannot check (W<row> empty)`; rows for features V3.0 lacks by design (R4, R5, R6, strain relief, wall fixing) are `fail (missing in V3.0, planned next version)`.
- Check report in `enclosure/v3.0/README.md`: the exact command, the tool output, and a table requirement -> `pass` / `fail` / `cannot check (W<row> empty)`.
- Acceptance: `python3 -m unittest enclosure/tools/test_mesh_check.py` passes from the repo root; `python3 enclosure/tools/mesh_check.py enclosure/v3.0/DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf` runs and its bounding boxes / triangle counts match `sources/case-v3-0-fusion` (any mismatch is reported to the orchestrator, not "fixed"); every checks.txt row has a requirement tag and a source; the orchestrator re-runs the commands and compares.

**A8.4 Docs (A6).**
- `docs/cookbook.md` step 4 item 3: "Case: print `enclosure/v3.0` (prototype; no label recess, BOOT hole, LED window, strain relief or wall fixing yet): [enclosure README](../enclosure/README.md)". "Open items": `TBD (027)` stays for the label size and the accepted case version.
- `docs/hardware/BOM.md`: line 49 and the 5.1 "Case" row -> "Case V3.0 (user Fusion design, `enclosure/v3.0`), PETG or ASA, not PLA; never mains inside" (status prototype); new 5.1 row "Carrier plate | 1 | user Fusion design, next case version (Q4) | TBD (027) | `concepts/productization` E". The 5.2 MAX3485 "Case" row stays as it is.
- Acceptance: only the listed lines change (`git diff --stat` shows the two docs files with small hunks); links resolve; cookbook step 8 "Size: `TBD (027)`" is unchanged (it changes when a version adds the label recess, A6).

**Report to the orchestrator:** the two SHA-256 values, the check report table, any mismatch with the wiki source page, and the commit hashes; the orchestrator relays to `wiki-keeper` (A7).

### Answers (user, 2026-12-05; AskUserQuestion, relayed by the orchestrator)
1. **Q1 Tooling: yes (A1 a).** Fusion 360 replaces OpenSCAD; PD7 amended. The `.scad` / params / stl deliverables are dropped. Agents check the user's exports (A5).
2. **Q2 Files: yes (A2).** Releases in `enclosure/v<X.Y>/` with the user's original file names: 3MF required, F3D as the editable original, STEP optional; a README per version. `Knowledgebase/raw/` keeps the V3.0 originals; later versions go straight to `enclosure/`.
3. **Q3 Lid: yes.** Keep the V3.0 snap fit. Two screws only if the P2 fit test shows the lid comes loose. E3 (lid part) amended.
4. **Q4 Carrier plate: the user, in Fusion,** as part of the next case version. A1 (c) (OpenSCAD plate by `product-dev`) is not used.

Consequences: 027 **done** stays gated on the filled worksheet (D-P5 gate, A4) = one case version accepted (A5 report without `fail` + P1-P9). The A8 work list is not gated. V3.0 can only reach `fit-tested`, not `accepted`.

### Questions for the user (as offered 2026-12-05; answered above)
1. Tooling: Fusion 360 replaces OpenSCAD (PD7 amended; the `.scad` / params / stl deliverables are dropped; agents check your exports). **Recommended: yes (A1 a).**
2. Files: releases in `enclosure/v<X.Y>/` with your original file names (3MF + F3D, STEP optional); raw keeps the V3.0 originals; next versions go straight to `enclosure/`. **Recommended: yes (A2).**
3. Lid: keep the V3.0 snap fit instead of the E3 two screws (screws only if the fit test shows the lid loosens). **Recommended: yes.**
4. Carrier plate: you design it in Fusion as part of the next version (alternative: `product-dev` makes it in OpenSCAD from W1 / W2). **Recommended: you, in Fusion**, so that one tool holds the whole case.
