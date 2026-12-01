# 026 Production P4: hardware pages, BOM, wiring (pin table + WireViz), measurement worksheet

Status: **approved 2026-11-30** (user; decisions H1-H4 answered, see the end). It implements phase P4 of the productization plan (wiki `concepts/productization` A, D, G; PD6, PD13; user, 2026-11-30: work with the MAX485 now, keep the 3.3 V MAX3485 option, new board types must be easy to add). Partial pass **done** (committed abd6f55 BOM `git mv` + pages + worksheet, 8f75523 rendered SVGs; 2026-12-01: orchestrator check of pin tables / YAML vs wiki s4 / s8 pass; firmware-reviewer H3 read approved for a builder, should-fixes and nits applied; acceptance 1 and 3 met). **Final pass open**, gate unchanged: the user's measurements (`docs/hardware/measurement-worksheet.md`) + hw-power decision + MAX3485 choice.

**Gate:**
- **Partial: open now.** Everything the wiki states can be written now.
- **Final:** after
  - the user's measurements (the worksheet below, filled and relayed);
  - the hw-power decision (location + supply, `concepts/node-power-supply` "Decisions": none yet);
  - the MAX3485 product choice.
- Until then those values are `TBD (<what decides it>)`.
- A **finalisation pass** (same implementer) fills them once `wiki-keeper` has recorded the answers in the wiki. Docs never take values from chat that are not in the wiki.

**Implementer:** `product-dev` (PD13; agent created by the orchestrator 2026-11-30). **Model: sonnet.**
- The WireViz YAML syntax needs care.
- So does the separation of facts from TBDs across five wiki pages.
- The pin table is safety-relevant (DE pull-down, crossed A/B, 3.3 V only).

**Review:**
- The orchestrator checks the pin tables and both YAML files against wiki `concepts/firmware-architecture` s4 line by line.
- Independent `firmware-reviewer` read of the pin tables (H3, approved 2026-11-30).
- `build-verifier` is not needed. WireViz rendering is checked by the implementer, and the output is committed.

**Fact rule:**
- Only wiki facts.
- Every dimension, product, part number and supply is `TBD` unless the wiki states it.
- External product classes (screw-terminal breakouts, Dupont leads, pluggable terminals) are named generically, as in wiki D, and marked *(external)*.
- **WireViz** is a user-approved host tool for docs only (PD6, *external*: PyPI, needs Graphviz). It is not an IDF component, and nothing in `firmware/` uses it.

## Goal
- A builder can assemble the current node (YD board + MAX485-M at 3.3 V) without soldering, and can see the MAX3485 variant side by side.
- A new board type is one folder under `hardware/boards/` plus its firmware overlay (023).
- The user gets one worksheet that collects every measurement the enclosure (027) and the final docs need.

## Files allowed to change
Moved:
- `docs/BOM.md` -> `docs/hardware/BOM.md` with `git mv`, so history is kept. It is then extended.

New:
- `docs/hardware/wiring.md`: pin tables for both variants, the rules, and links to the rendered diagrams.
- `docs/hardware/wiring.yml`: WireViz, MAX485-M variant.
- `docs/hardware/wiring-max3485.yml`: WireViz, MAX3485 variant (H2).
- `docs/hardware/wiring.svg`, `docs/hardware/wiring-max3485.svg`: rendered, committed, and marked generated (H1).
- `docs/hardware/measurement-worksheet.md`: the user worksheet.
- `hardware/README.md`: folder map and "how to add a board / module" (refers to `firmware/matter/boards/README.md` from 023).
- `hardware/boards/yd-esp32-s3-n16r8/board.md`.
- `hardware/rs485/max485-m.md`, `hardware/rs485/max3485.md`.

Not allowed:
- `firmware/**`;
- `docs/phase1-probe/**`, `docs/production/**`, the P3 docs (025);
- `production/**`, `enclosure/**`;
- the wiki.

The moved BOM changes a path that the wiki cites (`concepts/firmware-architecture` lines on `docs/BOM.md`). Report this so that `wiki-keeper` updates the reference.

## Wiki pages relied on
- `concepts/productization`: D (current build, 3.3 V variant, no soldering, user measurements), E (enclosure needs), Risks.
- `concepts/firmware-architecture`:
  - s4: wiring, DE rules, GPIO avoid list, termination, on-site wiring as amended 2026-11-28;
  - s6: D8, D13, D23 as amended, OS1-OS5, PR10;
  - s8: MAX3485 buying criteria + arrival tests + wiring; GND to "-" open; boot-window risk.
- `entities/yd-esp32-s3-coreboard`: connectors COM / USB, J1 / J2 pins, power path, BOOT / RST, LEDs, hazards, open questions.
- `entities/esp32-s3-wroom-1`: levels, temperature range, PCB antenna.
- `entities/max485`: module facts, B.2 measurements, R7, pull-ups, consequences, open items.
- `concepts/node-power-supply`: options, Gaps 11-18 (the worksheet reuses them), risks.
- `concepts/bus-topology`: on-site C.2-C.5 / D.1 (crossed, address 01, A-B ≈ 135 kΩ, no panel termination).
- `entities/ekwhctrl1`: "A A B B -" block shared with CP.

## Content (normative)
### `docs/hardware/wiring.md`
1. **Rules box (first):**
   - never "+ A B -" or CP;
   - A/B only with the node unpowered and mains off;
   - module VCC 3.3 V from the board 3V3, never 5 V, while RO goes direct to GPIO4 (OS4);
   - single 10 kΩ DE + /RE pull-down (D8);
   - node GND to "-": `TBD (022 I1)`, not connected as run;
   - never GND to PE;
   - BOOT only while running (wiki B hazard).
2. **Pin table, MAX485-M (current build)**, from wiki s4 and the on-site wiring as amended 2026-11-28:

   | Board pin | Signal | Module pin | Note |
   |---|---|---|---|
   | J1-5 GPIO5 | UART TX | DI | |
   | J1-4 GPIO4 | UART RX | RO | direct; the module's R1 pull-up only |
   | J1-6 GPIO6 | RTS -> DE | DE + /RE tied | 10 kΩ to GND |
   | J1-1/2 3V3 | VCC | VCC | |
   | J1-22 GND | GND | GND | |

   Module bus side: module A -> panel "B", module B -> panel "A" (crossed, any A / B terminal, C.2). R7 120 Ω fitted, no separate 120 Ω.
3. **Pin table, MAX3485 variant:**
   - the same logic wiring (wiki s8 "Wiring" with the 3.3 V module: no firmware change);
   - termination per the chosen module, `TBD (MAX3485 choice; s4 termination rule)`;
   - A / B polarity: crossed as on site unless the new module's labelling differs, `TBD (arrival test)`.
4. **No-soldering build** (wiki D):
   - screw-terminal breakout for the board (product and fit `TBD`);
   - the 10 kΩ between terminals;
   - Dupont leads;
   - a pluggable 2-pole A / B terminal at the case wall.
   - Generic, *(external)*.
5. **Power input:** `TBD (hw-power)`. The preferred input under evaluation is USB-C "COM" (node-power-supply Options 1), stated as "proposal, not decided".
6. **Diagrams:** links to the two SVGs and the render command (`wireviz docs/hardware/wiring.yml`).

### WireViz files
- One harness per file: board connector(s), the module, the 10 kΩ as a component, and the panel "A A B B -" block. Only the terminals used are shown, and CP is labelled "do not connect".
- The crossed A / B is visible in the diagram.
- Cable lengths `TBD` (the wiki only says "short leads, no star").
- Colours `TBD` unless the user gives them.

### `docs/hardware/BOM.md` (moved + extended)
- Keep sections 1-4 as they are; this is history.
- Add **section 5 "Product build (per unit)"** with a table per variant:

  | Item | Qty | Spec / product | Status | Source |
  |---|---|---|---|---|

  Rows:
  - board;
  - RS485 module (MAX485-M / MAX3485 `TBD`);
  - 10 kΩ;
  - screw-terminal breakout `TBD`;
  - Dupont leads;
  - pluggable 2-pole terminal;
  - power supply `TBD (hw-power)`;
  - case (027): PETG / ASA filament, not PLA (wiki E);
  - label paper (024 / PD11);
  - bus cable `TBD`.

### `hardware/boards/yd-esp32-s3-n16r8/board.md`
This is the template every future board copies. Sections:
- **Identity:** inferred, and why (entity page).
- **Firmware overlay:** path, id, pins.
- **Connectors:** COM / USB mapping, inferred.
- **Pins used.**
- **Pins to avoid:** wiki s4 list with reasons.
- **Power path and limits:** what is not stated (entity page open questions).
- **BOOT / RST:** BOOT = GPIO0 = strapping, plus the hazard.
- **LEDs:** PWR red on 3V3, TX1 / RX1 on UART0, RGB GPIO48.
- **Antenna:** PCB antenna; keep it at a wall, away from metal (wiki E).
- **Dimensions and mounting:** `TBD (worksheet)`.
- **Open questions:** from the entity page.

### `hardware/rs485/max485-m.md` and `max3485.md`
- **`max485-m.md`:** module facts, B.2 table, R7, pull-ups and their consequence (DE high while GPIO6 floats; the download-mode / boot-window risk was accepted by the user, OS2), 3.3 V out of the chip rating *(inferred)*, the fail-safe idle note, dimensions `TBD`.
- **`max3485.md`:** buying criteria and arrival tests verbatim from wiki s8:
  - no DE / /RE pull-ups;
  - no auto-direction;
  - termination absent or switchable;
  - strong bias / true fail-safe;
  - the arrival-test list including "DE about 0 V with GPIO6 undriven, ≥ 0.5 V -> stop";
  - bench B.1-B.7 to repeat.

  Product `TBD (user choice)`. State that this variant removes the download-mode DE hazard only if the chosen module really has no DE pull-up *(inferred from s4 / entity)*.

### `docs/hardware/measurement-worksheet.md` (for the user)
- A fill-in table. Columns: ID | what | how to measure | unit | value | photo file.
- Instructions at the top: measure unpowered; calliper or ruler; reference corner = the board's USB-C end, top side up; one photo per row with a ruler in view.
- Rows:
  - **W1 board:** length, width, PCB thickness, height of the tallest top part, height of the bottom parts / pins; mounting holes (count, diameter, centre positions); position of: USB-C COM, USB-C USB, BOOT, RST, PWR LED, RGB LED, antenna end; headers (pitch, length).
  - **W2 MAX485-M:** the same set, plus the screw-terminal position and the logic-header position.
  - **W3 MAX3485 module** (when chosen): the same as W2, plus the arrival tests from s8 (link, not a copy).
  - **W4 screw-terminal breakout** (when chosen): outline, holes, board fit (yes / no).
  - **W5 power supply** (when chosen): outline, terminals, mass.
  - **W6 location** (from node-power-supply Gaps 11-14, 16; link to them, do not copy):
    - box type, diameter, depth, free volume, material;
    - distance to the panel's "A A B B -";
    - cable route;
    - RSSI at the spot with the cover closed (target better than about -70 dBm, *external* rule of thumb).
  - **W7 label sticker:** printed size (from 024).
  - **W8 bus cable:** type, length, twisted (yes / no), shield (yes / no).
- Each row names the consumer: 027 parameter name, BOM row or wiring note.

## Acceptance checks
1. `git log --follow docs/hardware/BOM.md` shows the old history. Sections 1-4 are unchanged in content, and section 5 is added.
2. Both pin tables match wiki s4 and the on-site wiring as amended 2026-11-28: GPIO 5 / 4 / 6, 3V3, single 10 kΩ, crossed A / B, R7, RO direct. The orchestrator signs this off line by line.
3. `wireviz` renders both YAML files without error. The SVGs are committed and equal a fresh render. If WireViz is not installed, report it; the user installs it (host tool, PD6).
4. Every value not in the wiki is `TBD (<decider>)`. Each file ends with its TBD list. No invented part numbers or dimensions.
5. The worksheet covers every `TBD` dimension that 027 needs (cross-check with the 027 parameter list) and every hw-power gap item it links.
6. `hardware/README.md` explains adding a board in at most 10 steps and points to `firmware/matter/boards/README.md` (023). The "bus-touching, firmware-reviewer" rule is stated.
7. The report lists the wiki references to `docs/BOM.md` for `wiki-keeper`.

## Out of scope
- KiCad or a custom PCB (PD6).
- Choosing the power supply or location (hw-power track).
- Buying or choosing the MAX3485 module (user).
- Enclosure CAD (027). Firmware. Node GND experiments (022 I1).

## Decisions (answered by the user 2026-11-30)
- **H1-H4 (user, 2026-11-30):** recommended defaults as written below. H1: rendered SVGs in git. H2: two YAML files. H3: independent short read-only `firmware-reviewer` pass on the pin tables. H4: the user fills the worksheet markdown (or a photo of a printout); the orchestrator relays; `wiki-keeper` records before the finalisation pass.

The option texts below are kept as the record of what was offered.

- **H1. Rendered SVGs in git.** **Recommended:** yes. The docs stay readable without WireViz installed. They are regenerated whenever a YAML file changes.
- **H2. Two YAML files** (one per module). **Recommended:** yes. Alternative: one file with both modules, which is harder to read.
- **H3. Independent `firmware-reviewer` read of the pin tables.** **Recommended:** yes, as a short read-only pass. The table is what a builder wires to a live bus. Alternative: orchestrator check only (wiki G lists no reviewer for P4).
- **H4. Worksheet return path.** **Recommended:** the user fills the markdown, or a photo of a printout. The orchestrator relays it, and `wiki-keeper` records the values as user measurements (e.g. on `entities/yd-esp32-s3-coreboard` and `entities/max485`) before the finalisation pass.

## Amendment 2026-12-01: panel measurement rows (user D-P1..D-P3)

Status: **approved 2026-12-01 (user D-P1..D-P3)**. User decisions (user, 2026-12-01, AskUserQuestion; not in raw), after the architect's enclosure placement evaluation (options 3a / 3b / 4 / 5):
- **D-P1:** placement = **option 4**, a printed surface case next to or below the EKWHCTRL1 panel. Spec 027 scope is **unchanged**.
- **D-P2:** no thermal pre-test (no 027 P10).
- **D-P3:** add **all** proposed rows to the worksheet: W11.1-W11.9 and W6.11-W6.14. Rows needed only for options 3 / 5 stay in, marked optional.
- **D-P4 (note for the implementer):** the two Daikin PDFs (installation manual N420250A-06, Modbus quick reference r03) are in `raw/` but **not captured** yet. Do not take any value, dimension or wording from them. Every value cell stays empty.

The rest of this spec is unchanged. 027 is not touched.

**Implementer:** `product-dev`. **Model: haiku.** The change is mechanical: the rows, preamble and list bullets are given verbatim below, and nothing is inferred or rendered. **Review:** the orchestrator runs the acceptance checks below. No `firmware-reviewer` (nothing is wired or changed on the bus).

**File allowed to change:** `docs/hardware/measurement-worksheet.md` only. Everything else in "Files allowed to change" / "Not allowed" above stays as it is for this amendment, and no other file is touched.

**Gate effect:** the final pass's "user's measurements" now also include the rows marked **required (option 4)** below. Rows marked **optional (options 3/5)** may stay `not measured` without blocking the final pass.

### A1. Add to section W6 (append after row W6.10, same table)
Existing rows W6.1-W6.10 and the W6 preamble stay as they are. Append these four rows to the end of the W6 table:

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W6.11 | **Optional (kept for options 3/5, not needed for option 4).** Wall box behind the panel, and its offset | mains off; look only, from the side or with the panel front off (see W11 rules); box present (yes / no), type, inside diameter (or width x height) and depth; centre offset X, Y from the W11 reference corner | mm / text | | | hw-power (Gap 12); 027 scope check (options 3/5) |
| W6.12 | **Required (option 4).** Free wall area and clearances around the panel | from each panel edge (left, right, above, below) to the nearest obstacle (door frame, other device, floor, furniture, pipe); name the obstacle; wall surface material | mm / text | | | installer guide (node case placement); 027 req 2 (antenna at a wall, away from metal), req 7 (cable entry side) |
| W6.13 | **Optional (kept for options 3/5, not needed for option 4).** Chosen flush box product | product name or link, inside diameter (or width x height) and depth, as printed | text / mm | | | BOM; hw-power; 027 scope check (options 3/5) |
| W6.14 | **Optional (kept for options 3/5, not needed for option 4).** Chase route from the new box to the panel's cable window | route sketch or photo; length along the route to the W11.4 window | mm / text | | | BOM "bus cable"; installer guide (options 3/5) |

### A2. New section W11 (insert after section W10, before "TBD list")
Heading: `## W11. EKWHCTRL1 panel housing (placement option 4; added 2026-12-01, user D-P3)`

Preamble, verbatim, before the table:

> **Safety first. Read all of this before you start.**
> 1. **Mains off** before you open or take the front off the panel. The node is **unpowered** (USB unplugged, nothing wired to the panel).
> 2. **Measure the housing only**: outlines, holes, openings, positions. Do not measure, probe or test anything electrical.
> 3. **Never touch "+ A B -" or CP** (hard rule). Do not loosen any terminal screw.
> 4. **Do not pull, disconnect or extend any wire.** If the front unit does not come free without tension on a wire, do not separate it: write `not measured (front not opened)` for the rows that need it.
> 5. **W11.7 is by observation and photo only.** Do not move the front to find out how far the wires reach.
> 6. Reference: stand facing the panel as mounted. Reference corner = the **lower-left corner** of the part being measured (front unit, or base plate). X runs right, Y runs up, Z out from the wall. Unit mm, one decimal if you can; `n/a` if not applicable, never guess.
> 7. Rows marked **optional (kept for options 3/5, not needed for option 4)** may be left as `not measured`.

Table (same columns as the rest of the worksheet):

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W11.1 | **Required (option 4).** Front unit outline | front on, as mounted: width x height, and depth (how far it stands out from the wall) | mm | | | installer guide (node case placement next to / below the panel); 027 req 7 (cable entry side); W6.12 |
| W11.2 | **Optional (kept for options 3/5, not needed for option 4).** Base plate outline and thickness | only if the front came off without tension on any wire (rule 4): width x height; thickness of the plate | mm | | | 027 scope check (options 3/5) |
| W11.3 | **Optional (kept for options 3/5, not needed for option 4).** Base fixing holes | count; diameter; centre X, Y of each from the base reference corner; screw type if visible | mm / n | | | 027 scope check (options 3/5); installer guide (options 3/5) |
| W11.4 | **Required (option 4).** Base cable window | the opening in the base where the field wires come out of the wall: centre X, Y from the base reference corner; width x height | mm | | | installer guide (bus pair route into the panel); BOM "bus cable"; W6.14 |
| W11.5 | **Required (option 4).** Front-to-base engagement | how the front holds on the base (hooks, snap, screw), where (X, Y of each), and in which direction it opens; look and photo, do not force | text / mm | | | installer guide (opening the panel to land A / B); 027 scope check (options 3/5) |
| W11.6 | **Required (option 4).** Terminal block position on the rear of the front unit, and the tallest rear part | centre X, Y of the "A A B B -" block from the front reference corner (look, do not touch); which side its wire entries face; height of the tallest part on the rear face, named | mm / text | | | installer guide (landing A / B, lead length); BOM "bus cable"; 027 scope check (options 3/5, tallest rear part) |
| W11.7 | **Required (option 4).** Free field-wire slack | **by observation / photo only** (rule 5): estimate how far the front could move away from the base before any wire is tight; say "estimate" | mm (estimate) / text | | | installer guide (handling the front while landing A / B) |
| W11.8 | **Required (option 4).** Vents / slots, and metal | position and size of every vent or slot in the housing (front and sides); any visible metal part (plate, bracket, frame) and its position | mm / text | | | 027 req 2 (antenna away from metal), req 3 (vents); installer guide (node case must not cover the panel's vents) |
| W11.9 | **Required (option 4).** Existing knockout, bottom or side cable entry | present (yes / no); position X, Y and size of each; already used (yes / no) | yes / no + mm | | | installer guide (bus pair entry from the surface case); 027 req 7 (cable exit side); BOM "bus cable" |

### A3. Consumer legend (add, do not edit)
Add one new line directly after the existing "Consumers:" paragraph (that paragraph stays unchanged):

> Also: **installer guide** = [docs/installer-guide.md](../installer-guide.md) (task 025). **hw-power** = the hw-power track, [node-power-supply](../../Knowledgebase/wiki/concepts/node-power-supply.md). **027 scope check** = only needed if the placement option changes from option 4 (user D-P1, 2026-12-01).

### A4. TBD list (append bullets, do not edit existing ones)
Append to the end of the "TBD list":
- W6.11-W6.14, W11.1-W11.9: TBD (user). Added 2026-12-01 by the 026 amendment (user D-P1..D-P3).
- Required for placement option 4: W6.12, W11.1, W11.4, W11.5, W11.6, W11.7, W11.8, W11.9.
- Optional (kept for options 3/5, not needed for option 4): W6.11, W6.13, W6.14, W11.2, W11.3. These may stay `not measured`.
- W6.12 and W11 depend on the placement decision (D-P1, option 4), not on the hw-power decision.
- Panel values from the Daikin installation manual N420250A-06: TBD (capture of that raw file; not used until it is in the wiki).

### Acceptance checks (amendment)
Run from the repo root.
1. Every row ID appears exactly once as a table row:
   `for id in W6.11 W6.12 W6.13 W6.14 W11.1 W11.2 W11.3 W11.4 W11.5 W11.6 W11.7 W11.8 W11.9; do printf '%s ' "$id"; grep -c "^| $id |" docs/hardware/measurement-worksheet.md; done` -> each prints 1.
2. No value filled: every new row has empty Value and Photo file cells:
   `grep -E '^\| W(6\.1[1-4]|11\.[1-9]) \|' docs/hardware/measurement-worksheet.md | grep -vcE '\| \| \| [^|]+ \|$'` -> 0.
3. Each new row is marked exactly once as required or optional, as listed in A4:
   `grep -E '^\| W(6\.1[1-4]|11\.[1-9]) \|' docs/hardware/measurement-worksheet.md | grep -c 'Required (option 4)'` -> 8; the same with `Optional (kept for options 3/5, not needed for option 4)` -> 5.
4. The W11 heading exists once, after W10 and before "TBD list"; the W11 safety preamble contains "Mains off", "Measure the housing only", "Never touch \"+ A B -\" or CP", "Do not pull, disconnect or extend any wire" and "by observation and photo only".
5. Nothing existing is changed: `git diff -U0 docs/hardware/measurement-worksheet.md | grep -c '^-[^-]'` -> 0 (additions only; rows W1.1-W10.2, preambles, legend and existing TBD bullets unchanged).
6. No other file changed: `git status --porcelain` before and after the pass differ only in `docs/hardware/measurement-worksheet.md`, and the pass's commit (`git show --stat HEAD`) contains only that file.
7. No numeric value, product or dimension taken from the uncaptured Daikin PDFs (D-P4); the orchestrator reads the diff.
8. The report states the commit hash and repeats the D-P1..D-P3 decisions for `wiki-keeper` (placement option 4; no thermal pre-test; rows added).

### Out of scope (amendment)
- Any change to 027 (scope unchanged by D-P1; no P10 by D-P2).
- Filling values; capturing the Daikin PDFs (D-P4, `wiki-keeper`).
- Any other 026 file or the final pass.

## Amendment 2026-12-01 (2): hw-power rows (user H1-H4)

Status: **approved 2026-12-01 (user H4)**. User decisions (hw-power, user, 2026-12-01; not in raw), after the architect's evaluation "230 V from the panel wall box". They are recorded here only as far as the worksheet needs them; `wiki-keeper` records them in `concepts/node-power-supply` "Decisions":
- **H1:** the hard rule is kept: "+ A B -" and CP are never unlanded. If the panel base cannot come off without that, there is no feed from the panel's wall box.
- **H2:** supply architecture = a flush USB charging insert in a **new** flush box beside the panel, with a USB-A-to-C cable to the board's COM. Feed source (the panel's wall box or the nearest socket's box): pending the site checks.
- **H3:** the A / B lead has its own path into the panel's wall box.
- **H4:** add worksheet row **W6.15** "Base removable without lifting any field wire (look only): yes / no / unknown", and re-label W6.11, W6.13, W6.14 from "optional (kept for options 3/5, not needed for option 4)" to "required if the supply uses a wall box". The wording stays conditional as approved; because H2 uses a new wall box, the rows are required in practice.

The rest of this spec, including the first 2026-12-01 amendment, is unchanged, except as stated in "Supersedes" below. 027 is not touched.

**Implementer:** `product-dev`. **Model: haiku.** The change is mechanical: one new row, three marker replacements (plus one "What" text) and TBD bullets are given verbatim below. Nothing is inferred or rendered. **Review:** the orchestrator runs the acceptance checks below. No `firmware-reviewer` (nothing is wired or changed on the bus).

**File allowed to change:** `docs/hardware/measurement-worksheet.md` only. No other file is touched. **No commit by `product-dev`**: leave the change in the working tree; the orchestrator commits.

**Supersedes (first amendment, effect only; its text stays as it is):**
- W6.11, W6.13, W6.14 are no longer "optional (options 3/5)". They are **required if the supply uses a wall box**, and therefore part of the final pass's "user's measurements" gate while H2 stands. The same applies to the new row W6.15.
- The first amendment's acceptance checks 3 and 5 described that pass. They are replaced for this pass by checks 3 and 4 below.

### A1. Add row W6.15 (append directly after row W6.14, same W6 table)
Existing rows W6.1-W6.14 stay where they are. Insert this line directly after the `| W6.14 |` line, before the blank line that ends the W6 table:

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W6.15 | **Required if the supply uses a wall box.** Base removable without lifting any field wire (look only) | mains off; the node unpowered; front off only as the W11 rules allow (rules 1-4); **look only**: never touch "+ A B -" or CP, do not loosen any screw of the base, never lift, pull or unland a wire; judge from what you see whether the panel base could come off the wall with every field wire still landed; if you cannot tell without touching, write `unknown`; photo of the base and its wires | yes / no / unknown | | | hw-power (H1: feed source; "no" rules out the feed from the panel's wall box); installer guide |

### A2. Re-label W6.11, W6.13, W6.14 (the only allowed change to existing row lines)
In each of these three row lines, replace exactly this string:

- old: `**Optional (kept for options 3/5, not needed for option 4).**`
- new: `**Required if the supply uses a wall box.**`

Additionally, in **W6.13 only**, the "What" cell changes so that it names the H2 parts:

- old: `Chosen flush box product`
- new: `Chosen flush box product, and the USB charging insert + frame from the house's switch range`

Everything else in the three lines (How to measure, Unit, empty Value / Photo cells, Consumer) stays byte-identical. The resulting lines are exactly:

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W6.11 | **Required if the supply uses a wall box.** Wall box behind the panel, and its offset | mains off; look only, from the side or with the panel front off (see W11 rules); box present (yes / no), type, inside diameter (or width x height) and depth; centre offset X, Y from the W11 reference corner | mm / text | | | hw-power (Gap 12); 027 scope check (options 3/5) |
| W6.13 | **Required if the supply uses a wall box.** Chosen flush box product, and the USB charging insert + frame from the house's switch range | product name or link, inside diameter (or width x height) and depth, as printed | text / mm | | | BOM; hw-power; 027 scope check (options 3/5) |
| W6.14 | **Required if the supply uses a wall box.** Chase route from the new box to the panel's cable window | route sketch or photo; length along the route to the W11.4 window | mm / text | | | BOM "bus cable"; installer guide (options 3/5) |

Not changed: the W6 preamble, W6.12, all W11 rows, and the W11 safety preamble (its rule 7 still applies to W11.2 and W11.3).

### A3. TBD list
One existing bullet changes (the only allowed change to an existing TBD bullet), because it now lists rows that are no longer optional:

- old: ``- Optional (kept for options 3/5, not needed for option 4): W6.11, W6.13, W6.14, W11.2, W11.3. These may stay `not measured`.``
- new: ``- Optional (kept for options 3/5, not needed for option 4): W11.2, W11.3. These may stay `not measured`.``

Append these bullets to the end of the "TBD list" (after the "Panel values from the Daikin installation manual" bullet):
- W6.15: TBD (user). Added 2026-12-01 by the 026 amendment (2) (user H4).
- Required if the supply uses a wall box: W6.11, W6.13, W6.14, W6.15 (user H4, 2026-12-01). The approved supply (user H2, flush USB charging insert in a new flush box beside the panel) uses a wall box, so these are required while H2 stands.
- Feed source of the new flush box (the panel's wall box or the nearest socket's box): TBD (hw-power, after W6.11, W6.15 and W6.7; user H1/H2).

Resulting counts: required (option 4) = 8 rows (unchanged); required if the supply uses a wall box = 4 rows; optional (options 3/5) = 2 rows.

### Acceptance checks (amendment 2)
Run from the repo root. Record `git rev-parse HEAD` and `git status --porcelain` before the pass.
1. Every row ID appears exactly once as a table row:
   `for id in W6.11 W6.12 W6.13 W6.14 W6.15 W11.1 W11.2 W11.3 W11.4 W11.5 W11.6 W11.7 W11.8 W11.9; do printf '%s ' "$id"; grep -c "^| $id |" docs/hardware/measurement-worksheet.md; done` -> each prints 1. W6.15 is the line directly after W6.14: `grep -n -E '^\| W6\.1[45] \|' docs/hardware/measurement-worksheet.md` shows consecutive line numbers.
2. No value filled: `grep -E '^\| W(6\.1[1-5]|11\.[1-9]) \|' docs/hardware/measurement-worksheet.md | grep -vcE '\| \| \| [^|]+ \|$'` -> 0.
3. Markers, rows only (`grep -E '^\| W(6\.1[1-5]|11\.[1-9]) \|' docs/hardware/measurement-worksheet.md | grep -c '<marker>'`):
   - `Required if the supply uses a wall box` -> 4 (W6.11, W6.13, W6.14, W6.15);
   - `Required (option 4)` -> 8;
   - `Optional (kept for options 3/5, not needed for option 4)` -> 2 (W11.2, W11.3).
4. Removed / modified lines are limited to the three re-labelled rows and the one TBD bullet:
   `git diff -U0 docs/hardware/measurement-worksheet.md | grep -E '^-' | grep -v '^---'` prints exactly 4 lines, starting with `-| W6.11 |`, `-| W6.13 |`, `-| W6.14 |` and `-- Optional (kept for options 3/5`.
   Added lines (`grep -E '^\+' | grep -v '^+++'`) are exactly: the 3 replacement rows, the W6.15 row, the replacement TBD bullet and the 3 appended TBD bullets (8 lines).
   W6.11 and W6.14 differ from HEAD only in the marker:
   `for id in W6.11 W6.14; do diff <(git show HEAD:docs/hardware/measurement-worksheet.md | grep "^| $id |" | sed 's/\*\*Optional (kept for options 3\/5, not needed for option 4)\.\*\*/**Required if the supply uses a wall box.**/') <(grep "^| $id |" docs/hardware/measurement-worksheet.md) && echo "$id ok"; done` -> both "ok". W6.13 equals the line given verbatim in A2.
5. The W6.15 row contains "mains off", "look only", "never touch \"+ A B -\" or CP", "do not loosen any screw of the base" and the unit `yes / no / unknown`.
6. No other file changed and no commit: `git rev-parse HEAD` is unchanged, and `git status --porcelain` after the pass differs from the recorded one only by ` M docs/hardware/measurement-worksheet.md`.
7. No value, product or dimension taken from the uncaptured Daikin PDFs (D-P4 still applies); the orchestrator reads the diff.
8. The report repeats H1-H4 for `wiki-keeper` (hard rule kept; supply = flush USB insert in a new box beside the panel, feed source pending; A / B own path; W6.15 added and W6.11 / W6.13 / W6.14 re-labelled).

### Out of scope (amendment 2)
- Any change to 027.
- Choosing the feed source, the flush box, the USB insert or the frame (hw-power track, user).
- Filling values; capturing the Daikin PDFs (D-P4, `wiki-keeper`).
- Any other 026 file, any other worksheet row or preamble, the final pass, and committing.
