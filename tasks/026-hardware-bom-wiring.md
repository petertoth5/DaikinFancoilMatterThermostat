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
