# 027 Production P5: parametric enclosure (OpenSCAD)

Status: **approved 2026-11-30** (user; decisions E1-E3 answered, see the end), **clarified 2026-12-01** (user D-P1, D-P2, D-P5; no scope change). It implements phase P5 of the productization plan (wiki `concepts/productization` A, E, G; PD7, PD11, PD13; user, 2026-11-30). Implementation waits for the gate below (skeleton exception unchanged).

**Gate: closed.** It opens after both of these:
- 026 (P4) is final, with the measurement worksheet filled and recorded in the wiki;
- the hw-power **location** has been decided (node-power-supply "Decisions").

**Clarified 2026-12-01 (user D-P1, D-P5):**
- The hw-power **location** is decided by D-P1: **option 4**, a printed surface case next to or below the EKWHCTRL1 panel. This gate item is therefore met (the wiki record by `wiki-keeper` follows).
- The gate is now only: 026 final, with the measurement worksheet filled and recorded in the wiki, **including the 2026-12-01 amendment rows required for option 4: W6.12, W11.1, W11.4-W11.9**.
- The hw-power **supply option is not a gate** (D-P5). Until it is chosen, the power-cable entry (req 7) stays a parameter with the default USB-C "COM".

~~If the decided location is the panel's own wall box, or a box that already has its own cover (location (a) or (b) with option B), this case may not be needed in its current form. **The architect re-checks the scope at the gate before implementation.**~~
*(Clarified 2026-12-01, user D-P1: this caveat no longer applies. The location is option 4, a surface case next to / below the panel, not a wall box. The 027 scope is unchanged; no scope re-check at the gate is needed.)*

One exception: the parametric skeleton (module structure, parameter files with `TBD` asserts) may be drafted before the gate. It must not render until the measurements exist (acceptance 2).

**Implementer:** `product-dev` (PD13; agent created by the orchestrator 2026-11-30). **Model: sonnet.** Parametric OpenSCAD with variant parameter files and assert-driven TBD handling is design work. It is not mechanical.

**Review:**
- No `firmware-reviewer`: no firmware and no wiring change.
- The orchestrator checks the parameter values against the wiki (worksheet values recorded by `wiki-keeper`).
- The user runs the print and fit acceptance (section "Print and test acceptance").

**Fact rule:**
- Every dimension comes from the wiki (the user's worksheet measurements, once recorded) or is a derived clearance stated as a design choice in the params file.
- No dimension is guessed from product photos or external drawings.
- Unknowns stay `undef` with an `assert` that names the worksheet row.
- **OpenSCAD** is a user-approved host tool for CAD only (PD7, *external*). It is not an IDF component.

## Goal
One parametric case source plus one parameter file per board + module combination, so that:
- a new board or module is one new params file;
- the case meets the wiki E requirements;
- STLs are produced reproducibly for printing.

## Files allowed to change (all new)
- `enclosure/dmt-case.scad`: geometry only. It includes a params file chosen with `-D params="..."` or one `include` line (E1).
- `enclosure/params/yd-esp32-s3-n16r8-max485m.scad`: the current build.
- `enclosure/params/yd-esp32-s3-n16r8-max3485.scad`: the module values stay `undef` until the module is chosen.
- `enclosure/README.md`:
  - render commands;
  - print settings (PETG or ASA, not PLA, wiki E);
  - the "never mains inside" rule;
  - how to add a variant;
  - the acceptance steps below.
- `enclosure/stl/<params-name>-{base,lid}.stl`: generated, committed per E2.

Nothing outside `enclosure/`.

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
10. Every dimension parameter without a measured value is `undef` and is guarded by `assert(!is_undef(x), "TBD: worksheet <row> <what>")`.

## Acceptance checks
1. `openscad -o <scratch>/x.stl -D 'params="yd-esp32-s3-n16r8-max485m"' enclosure/dmt-case.scad` (or the E1 equivalent) renders base and lid without warnings, using the measured values.
2. With a params file that still has `undef` values (the MAX3485 file before its module is chosen), rendering **fails** with assert messages that name each worksheet row.
3. The README commands reproduce the committed STLs. The orchestrator compares sizes or hashes after a fresh render.
4. Every number in the params files is either a measured value with its worksheet row ID in a comment, or a clearance or design choice labelled as such.
5. Lint-like check: the `.scad` files contain no hard-coded dimension outside the params files, apart from 0 and mathematical constants (orchestrator grep for numeric literals in `dmt-case.scad`; each hit justified).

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
- Firmware, wiring and BOM changes (026).

## Decisions (answered by the user 2026-11-30)
- **E1-E3 (user, 2026-11-30):** recommended defaults as written below. E1: `params` string via `-D` plus one `include` switch. E2: STLs in git per params file. E3: BOOT pin-hole only, no RST hole; lid with two screws (screw size `TBD`, the user's stock).

The option texts below are kept as the record of what was offered.

- **E1. Variant selection.** **Recommended:** a `params` string passed with `-D`, plus one `include` switch inside `dmt-case.scad`. One command per variant, and no file editing to switch. Alternative: a copy of `dmt-case.scad` per variant (duplicated geometry).
- **E2. STLs in git.** **Recommended:** yes, per params file, so that the user can print without OpenSCAD. This matches PD8 for firmware bins. Alternative: STLs built locally only.
- **E3. Access holes.**
  - **Recommended:** BOOT pin-hole only, as in wiki E. No RST hole: a held RST on a wired bus is forbidden by the hard rules, and a power-cycle does the same job.
  - Lid fastening: **recommended** two screws *(the screw size goes in the params file; TBD by the user's stock)*. Alternative: a snap fit.
