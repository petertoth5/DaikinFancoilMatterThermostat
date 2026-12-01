# 025 Production P3: user, installer, commissioning and flashing docs; release notes and changelog templates

Status: **approved 2026-11-30** (user; decisions D1-D3 answered, see the end). It implements phase P3 of the productization plan (wiki `concepts/productization` F and G; PD1, PD9, PD11, PD13; user, 2026-11-30). Draft pass **done** (committed bedc52b, 2026-12-01; orchestrator fact check of the installer-guide hard rules: pass; user decision 2026-12-01: keep "today's code: 5 s" next to `TBD (024 T1.5)`). **Final pass + re-sync open:** after 023 / 024 and the 022 approval (`docs/production/install-checklist.md` does not exist yet).

**Gate:**
- **Drafts: open now** (wiki G: "drafts now").
- **Final: after 024 (P2).**
- **Values that come from P1 / P2 / hw-power:** marked `TBD (<source>)` until then. Examples: the release version, the `flash.sh` options as built, the `fctry` log line, the label layout, power, location, enclosure.
- A **re-sync pass** after 023 and 024 are committed replaces each `TBD` with the implemented value. This is the same rule as the 022 re-sync. In the same pass, every quoted console string and command is checked against the sources.

**Implementer:** `product-dev` (PD13; agent created by the orchestrator 2026-11-30). **Model: sonnet.**
- The docs pull facts from many wiki pages.
- Every fact must be sourced or marked TBD.
- The installer guide carries safety rules where wording matters.
- That is more judgement than haiku's mechanical writing in 022.

**Review:**
- No `firmware-reviewer`: docs only.
- The orchestrator does a **fact check**: every statement in the installer guide's hard-rules section against RESUME.md and the wiki pages cited, line by line.
- In the re-sync it greps the quoted strings and commands against the sources.

**Fact rule:**
- Only facts from the wiki (and, for commands, the committed scripts of 023 / 024) are used.
- Anything not stated is `TBD`.
- External controller behaviour (SmartThings, HA, Apple, Google) is labelled *(external)*, as the wiki labels it.
- No invented product names, dimensions, supplies or timings.

## Goal
Short, plain markdown documents for four audiences (wiki F), plus release-notes and changelog templates. PDF output is later and optional.

## Files allowed to change (all new)
- `docs/user-guide.md`
- `docs/installer-guide.md`
- `docs/commissioning.md`
- `docs/flashing.md`
- `production/RELEASE-NOTES.template.md`. `make_release.sh` (023) copies it into each release folder if it exists.
- `CHANGELOG.md` (repo root, wiki A "Elsewhere").

Nothing else:
- `docs/phase1-probe/**` and `docs/production/**` (022) are referenced, not edited;
- `docs/hardware/**` belongs to 026.

## Wiki pages relied on
- `concepts/productization`: all sections; hazard B; process C; docs table F; risks.
- `concepts/firmware-architecture`:
  - s4 wiring;
  - s5 mapping: EP1 / EP2, PR2-PR5, PR7 / PR8, "Commissioning", "SmartThings rendering";
  - s6 OS1-OS6, PR1-PR14, R1-R3, I1-I5 status;
  - s8 open items.
- `concepts/node-power-supply`: options, risks: floating GND, never GND to PE, separation from power cables. **No decision yet.**
- `concepts/dev-environment`: controllers, SmartThings gotchas, HA via python-matter-server, flashing from WSL2.
- `concepts/bus-topology`: on-site facts, crossed wiring, address 01.
- `entities/ekwhctrl1`, `entities/max485`, `entities/yd-esp32-s3-coreboard`.
- RESUME.md "Hard rules".
- Specs 022 (install checklist), 023, 024.

## Content (normative; wording free, short sentences, one idea per line)
### `docs/installer-guide.md`: hard rules first
1. **Hard rules** (the first section, before anything else), each with its source:
   - Never touch "+ A B -" or CP.
   - Connect or disconnect A/B only with the node unpowered and mains off.
   - No flashing, BOOT or held RST with A/B wired.
   - **New: press BOOT only while the node is running; never hold BOOT while powering up or resetting.** Reason: with the current MAX485-M module the transmitter may then stay enabled on the bus (wiki `concepts/productization` B, `entities/max485`). **Factory reset only with A/B disconnected** until the 024 T1.5 result is in; then `TBD (024 T1.5)`.
   - MAX485-M VCC from the board 3V3 pin, never 5 V (OS4).
   - Never connect node GND to PE (node-power-supply Risks).
   - Node GND to "-": `TBD (022 I1, open)`. As run on 2026-11-28 it was **not connected**.
   - Mains work only by a qualified person, with mains disconnected at the master switch and checked dead (Daikin manual p1, via node-power-supply).
   - Keep the bus cable separate from power cables (manual p3).
   - No mains inside the printed case (wiki E).
2. **What is connected:**
   - one A and one B of the EKWHCTRL1 "A A B B -" block, wired **crossed** as run (module A -> panel "B", module B -> panel "A", C.2 / D.1);
   - panel address 01;
   - nothing else on that port.
3. **Parts and wiring:** link to `docs/hardware/wiring.md` and `BOM.md` (task 026). Do not repeat the pin table, so that it exists in only one place.
4. **Power:** `TBD (hw-power decision)`. List the options from node-power-supply as "under evaluation", not as instructions.
5. **Location and Wi-Fi:** `TBD (hw-power location)`.
   - Target RSSI better than about -70 dBm *(external rule of thumb, as in the wiki)*.
   - 2.4 GHz only.
6. **Install steps:** reference `docs/production/install-checklist.md` (022) sections S and R. Do not copy them.
7. **Fallback:**
   - unplug the node: the panel works alone (D.11 / F.3);
   - read-only image: `docs/flashing.md`.

### `docs/user-guide.md`
- **What it does**, from s5:
  - one thermostat with Heat / Cool / Off (no Auto);
  - setpoint in 0.5 °C steps;
  - limits come from the panel (today 16-28 °C), and writes outside them are refused;
  - fan Low / High / Auto;
  - fan Off is refused, because standby goes through the thermostat mode Off;
  - the panel always wins (a local change during a pending app change cancels the app change);
  - the room temperature shows "unknown" when the bus is offline.
- **Known UX points** (s5, *external* where the wiki says so):
  - the slider shows 5-40 °C, but only the panel limits are accepted;
  - SmartThings offers fan off, which is refused.
- **Factory reset:**
  - hold BOOT while the node runs, for the time stated in `TBD (024 T1.5)` (today's code: 5 s);
  - the BOOT warning, verbatim from the installer guide;
  - a reset removes all controller pairings and keeps the setup code (`fctry`).
- **Setup code:** keep the card. The sticker sits in the case recess. Losing both means re-provisioning with `--first` (`TBD (024)`).
- **If something is wrong:** the panel keeps working when the node is unplugged.

### `docs/commissioning.md`
1. **Prerequisites** (dev-environment gotchas):
   - 2.4 GHz SSID;
   - phone Bluetooth and Location on;
   - controller on the same LAN;
   - IPv6 and mDNS on;
   - AP / client isolation off.
2. **QR / manual code** from the label. BLE window about 15 min *(external)*. After a reset the window opens again.
3. **SmartThings** (site controller): "not certified" prompt -> continue *(external)*. Expected rendering: one device, Heat / Cool / Off, fan off / low / high / auto (s5).
4. **Home Assistant** via python-matter-server: the reference controller (PR11).
5. **Apple / Google:** uncertain with an uncertified device *(external)*; Google needs a developer-console project (wiki Risks).
6. **Multi-admin:** possible *(external, unverified)*.

### `docs/flashing.md`
- IDF v6.0.2 environment.
- WSL2 + usbipd (`/dev/ttyACM0`, COM port).
- `flash.sh` usage as built in 023 / 024: `--update` (keeps pairings) vs `--first` (erase, pairings lost); `--fctry`; the `AB-OFF` gate.
- Variants W / RO and when to use RO (021b R2 / R3).
- How to check a release: `SHA256SUMS`, `manifest.json`.
- The boot lines to expect.
- Rollback: an older release with `--update`; the phase-1 probe image only per 022 F.2 (needs erase and re-commissioning).

### `production/RELEASE-NOTES.template.md`
Sections:
- version / hash / board / variants (from the manifest);
- user-visible changes;
- bus-relevant changes (always present; "none" is allowed);
- flashing notes (`--update` sufficient?);
- known issues (copy the open items that apply from s8 / productization Risks);
- verification (build-verifier, firmware-reviewer, on-device checks run).

### `CHANGELOG.md`
- Keep-a-Changelog style.
- Entries with facts only:
  - `v1.0.0`: production image = 021b, `9f5edea` content, accepted on site per 022 W (date `TBD` until acceptance);
  - `v1.0.1` (P1, `TBD`);
  - `v1.1.0` (P2, `TBD`).

## Acceptance checks
1. All six files exist with the sections above. The installer guide **starts** with the hard rules, including the BOOT rule.
2. Every hard rule has its source (RESUME.md, or wiki page plus section). The orchestrator ticks them line by line.
3. No dimension, supply, product name, time or string appears that is not in the wiki or in the committed 022 / 023 / 024 files. The rest is `TBD (<what decides it>)`. List all TBDs at the end of each file.
4. No instruction touches "+ A B -" or CP, flashes with A/B wired, or presses BOOT at power-up.
5. External claims are labelled *(external)*.
6. Re-sync pass (after 024): zero `TBD` left that 023 / 024 can answer, and quoted strings match the sources (orchestrator grep).

## Out of scope
- Hardware pages, BOM, wiring tables (026).
- The enclosure (027).
- The install checklist (022, already written).
- PDF output.
- Translations.
- Scheduling.
- Firmware changes.

## Decisions (answered by the user 2026-11-30)
- **D1-D3 (user, 2026-11-30):** recommended defaults as written below. D1: flat `docs/*.md`, `CHANGELOG.md` at the repo root, the template in `production/`. D2: English. D3: "factory reset only with A/B disconnected" in both guides until 024 T1.5; revisit after T1.5.
- Related answers from 023 / 024 (user, 2026-11-30) that the docs use: release `v1.0.1` = P1 and `v1.1.0` = P2 (023 V1); the node reports no product, vendor or serial strings (024 F3), so the docs name none; the serial on the label is a local number (`NNN`).

The option texts below are kept as the record of what was offered.

- **D1. Doc locations.** **Recommended:** flat `docs/*.md`, `CHANGELOG.md` at the repo root, and the template in `production/`. These follow wiki A; the plan text does not fix the exact doc file names.
- **D2. Language.** **Recommended:** English, like all project docs. Alternative: also a translated user guide later.
- **D3. Factory-reset rule** until 024 T1.5. **Recommended:** "factory reset only with A/B disconnected" in both guides. It is the safe reading of the new hazard. Revisit after T1.5.
