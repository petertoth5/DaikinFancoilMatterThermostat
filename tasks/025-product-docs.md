# 025 Production P3: user, installer, commissioning and flashing docs; release notes and changelog templates

Status: **approved 2026-11-30** (user; decisions D1-D3 answered, see the end). It implements phase P3 of the productization plan (wiki `concepts/productization` F and G; PD1, PD9, PD11, PD13; user, 2026-11-30). Draft pass **done** (committed bedc52b, 2026-12-01; orchestrator fact check of the installer-guide hard rules: pass; user decision 2026-12-01: keep "today's code: 5 s" next to `TBD (024 T1.5)`). **Final pass + re-sync open:** after 023 / 024 and the 022 approval (`docs/production/install-checklist.md` does not exist yet). **Cookbook amendment approved 2026-12-05** (user; see "Amendment 2026-12-05"); cookbook pass open.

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

## Amendment 2026-12-05: cookbook (approved by the user 2026-12-05)
Approved 2026-12-05 by the user (AskUserQuestion, relayed by the orchestrator): plan approved as drafted, including the standing rule. Answers Q1-Q4 are recorded at the end of this section.

User request 2026-12-05 (chat, relayed; not in raw): one straightforward how-to that covers getting the latest firmware, flashing, commissioning, generating the QR code, and everything else needed to bring a new device up from scratch. User decisions 2026-12-05 (relayed): describe the **final flow**; **no PDF**, plain GitHub markdown, simple; keeping the guide current is **mandatory** from now on. This amends "PDF output is later" in Goal: there will be no PDF.

### File
One new file, **`docs/cookbook.md`**, that walks through one device from start to finish. It is the short path. For detail it **links** to the existing guides and does not copy them. One fact lives in one place.

Sections (numbered steps, one idea per line):
0. **What this is** (3-5 lines): a Matter-over-Wi-Fi thermostat node for the Daikin EKWHCTRL1 panel. It is the only Modbus master on the panel's "A A B B -" port. It is not certified (hobby / small batch).
1. **Safety**. Copy the bold headline of installer-guide §1 rules 1, 2, 3, 4, 5, 6 and 11 **word for word**, with no paraphrase. Add one line: "`flash.sh` does not check this; disconnecting A/B is your job (D-P7)." Then link to [installer guide §1](installer-guide.md#1-hard-rules-read-first) for the sources and the other rules.
2. **What you need**:
   - Parts: link [BOM §5.1](hardware/BOM.md).
   - PC: Linux or WSL2. IDF v6.0.2 in `~/esp/esp-idf-v6.0.2`, activated with `. ~/esp/esp-idf-v6.0.2/export.sh`. Under WSL2, `usbipd-win`. Also `sudo apt install qrencode` and a clone of this repo.
   - A Matter controller: SmartThings, or HA as the reference controller.
3. **Get the latest firmware**: `git pull`. The newest `production/releases/vX.Y.Z/` folder is the latest release. Read its `RELEASE-NOTES.md` and `CHANGELOG.md`. Tag: `(pending v1.0.1)`.
4. **Build the node**: [wiring §2](hardware/wiring.md), no-soldering §4. Power: `TBD (hw-power)`. Case: `TBD (027)`.
5. **Make the codes, QR and label**: `production/provision.sh --serial NNN --board yd-esp32-s3-n16r8 --module max485-m --release vX.Y.Z`. List what it writes. `devices/` holds secrets and is never committed; commit only the new `devices.csv` row. Tag: `(pending v1.1.0)`.
6. **Flash a new node** (A/B disconnected):
   - Run `production/flash.sh --release vX.Y.Z --board yd-esp32-s3-n16r8 --variant w --first --fctry production/devices/NNN/fctry.bin --port /dev/ttyACM0 --dry-run`.
   - Then run the same command without `--dry-run`.
   - Link [flashing](flashing.md) for variants and rollback.
   - Tag: `(pending v1.1.0)`.
7. **Bench check** (A/B still disconnected): the boot lines that `flash.sh` prints, plus `dmt-matter fabrics=<n> discriminator=<d>`. `<d>` must equal the label. The console command comes only from the wiki or the scripts, otherwise it is `TBD (023 A)`.
8. **Label**: print `production/devices/NNN/label.svg`. The sticker goes on the node and the card goes to the user. Size: `TBD (027)`.
9. **Install**: [installer guide](installer-guide.md).
10. **Commission**: scan the label QR. Link [commissioning](commissioning.md).
11. **Update an installed node**: `production/flash.sh --release vX.Y.Z --board yd-esp32-s3-n16r8 --variant w --update --port /dev/ttyACM0`. Pairings are kept. A/B must be disconnected.
12. **Factory reset**: link [user guide §4](user-guide.md#4-factory-reset). A/B must be disconnected.
13. **If something is wrong** (at most 4 lines):
    - Unplug the node; the panel works alone.
    - Use the RO variant.
    - Check the commissioning prerequisites.
    - `flash.sh` REFUSED messages: read the line it prints.
- **End:** a list of the `pending` and `TBD` items.

**Gap tag:** every step that the committed scripts support, but whose release does not exist yet, gets exactly `(pending v1.0.1)` (release folders, 023 A) or `(pending v1.1.0)` (`fctry`, QR, `--fctry`, 024 A). The tag is plain text so it can be found with grep. Remove it when the release exists. `TBD (<source>)` stays reserved for values nobody knows yet.

**Existing guides:** do not trim them. Add one line at the top of each of the 4 guides: "Short path: [cookbook](cookbook.md)". In the same pass, fix in `docs/flashing.md` and `docs/commissioning.md` only the statements that the committed 023 B / 024 B files already answer (Q3): `flash.sh` exists (not "planned, not built"), the board id, the `--fctry` / `--first` rule, the discriminator line, and D-P7 (`flash.sh` does not prompt about A/B). Everything else waits for the 025 final re-sync.

**Root `README.md`** (smallest change):
- Replace the stale **Status** paragraph with two lines: "Status: firmware in development; production tooling on `main`; see `RESUME.md`." and "**Start here:** [docs/cookbook.md](docs/cookbook.md)."
- Allowed (product-dev now owns the file, Q2): also fix the stale `.claude/agents/` "none defined yet" row.
- Change nothing else.

### Fact rule and safety
- The 025 fact rule applies.
- Every command is taken from the committed `production/flash.sh` / `provision.sh` (`--help`) and `production/README.md`. Boot lines come from the end of `flash.sh`, and the discriminator line from `production/test-plans/p2-factory-data.md` T1.3.
- Do not invent an interim "build from source" path; the user asked for the final flow (Q4).
- No real codes or serials appear; use `NNN` and `vX.Y.Z` only.

### Standing rule (user: mandatory; approved 2026-12-05)
Who applies it: the `CLAUDE.md` and `.claude/agents/product-dev.md` lines (and the Q2 allowed-path addition) are applied by a **separate product-dev run under explicit user approval**, not by the cookbook pass. `RESUME.md` and the wiki lines are applied by **wiki-keeper**.
- **Root `CLAUDE.md`, new section:**
  > ## User docs must stay current (mandatory, user 2026-12-05)
  > - `docs/cookbook.md` is the start-to-finish recipe for a new device. Any change to firmware behaviour, production scripts, hardware, wiring, enclosure or the process updates `docs/cookbook.md` and the guides it links **in the same step and commit**.
  > - Keep the guides clean, minimal, user friendly and current: short numbered steps, one fact in one place (link, do not copy), commands exactly as the committed scripts print them.
  > - A step that is not possible yet carries `(pending vX.Y.Z)`; remove the tag when that release exists.
- **`.claude/agents/product-dev.md`, Rules:**
  > - Docs stay current (CLAUDE.md "User docs must stay current"): if your task changes a script, option, part, wiring, enclosure or process step, update `docs/cookbook.md` and the linked guide in the same task and list it in the report.
- **Orchestrator checklist (prompt not in the repo):**
  > Before accepting or committing any task: does it change firmware behaviour, a production script, hardware, wiring, enclosure or the process? If yes, `docs/cookbook.md` (and the linked guides) are updated in the same commit (dispatch product-dev if the implementer cannot write `docs/`); otherwise the task is not done.
- **`RESUME.md`, a line near the top that applies to all tracks (wiki-keeper):**
  > - **Docs current (user, mandatory, 2026-12-05):** every change to firmware, production scripts, hardware, wiring, enclosure or process updates `docs/cookbook.md` (+ linked guides) in the same step/commit; guides stay clean, minimal, user friendly.
- **Wiki** `concepts/productization` F docs table: add a cookbook row and the standing rule (wiki-keeper).

### Implementer, review, acceptance
- **Implementer:** `product-dev`, **sonnet**. The step text is short, but it carries word-for-word safety lines and commands that must match the scripts exactly, plus link and anchor judgement. Haiku has misquoted in the past (022).
- **Review:**
  - The orchestrator fact-checks every command against `--help` and `production/README.md`, and every safety line against installer-guide §1 and RESUME, line by line.
  - No `firmware-reviewer`: the change is docs only and touches no bus.
- **Files allowed to change (this amendment, nothing else):**
  - `docs/cookbook.md` (new);
  - `docs/user-guide.md`, `docs/installer-guide.md`: one "Short path" line each;
  - `docs/commissioning.md`, `docs/flashing.md`: one "Short path" line each + the Q3 fixes;
  - root `README.md`: Status lines, "Start here" line, optionally the `.claude/agents/` row (Q2).
- **Acceptance:**
  1. The sections above exist, with Safety second. The whole file is about 150 lines at most (2-3 screens) and has no PDF.
  2. The safety lines are identical to the installer-guide §1 headlines (diff).
  3. Every command string appears in the scripts' `--help` or `production/README.md` (grep). Its options are a valid combination per `flash.sh`.
  4. Every relative link resolves to an existing file, and every `#anchor` matches a GitHub heading slug in its target.
  5. Every gated step carries `(pending v1.0.1)` or `(pending v1.1.0)`; the end list matches `grep -c "pending v"`.
  6. No secret, real code, invented value, emoji or controller claim without the *(external)* label.
  7. `README.md`: only the Status / "Start here" lines and optionally the `.claude/agents/` row changed.
  8. `docs/flashing.md` / `docs/commissioning.md`: besides the "Short path" line, only the Q3 statements changed, each traceable to a committed 023 B / 024 B file.

### Gate
- May start now. The cookbook is a 025 draft-level document, and "Drafts: open now" covers it.
- Its final form comes with the 025 final / re-sync after 023 A / 024 A, which also removes the `pending` tags.
- It does not conflict with 023 / 024. It runs nothing: no provisioning of real units, no flashing, no `firmware/` edits.

### Answers (user, 2026-12-05)
- **Q1:** plain `(pending vX.Y.Z)`, no emoji.
- **Q2:** root `README.md` is added to product-dev's allowed paths. product-dev replaces the stale Status paragraph and adds "Start here: docs/cookbook.md"; it may also fix the stale `.claude/agents/` "none defined yet" row.
- **Q3:** fix now, in the same pass, only the `docs/flashing.md` / `docs/commissioning.md` statements that committed 023 B / 024 B files already answer (`flash.sh` exists, board id, `--fctry` / `--first` rule, discriminator line, D-P7 no prompt). The rest waits for the 025 final re-sync.
- **Q4:** final flow only, with pending tags (user decision).

### Questions for the user (as asked)
- **Q1. Tag format.** **Recommended:** plain `(pending v1.1.0)`: it has no emoji and can be found with grep. Alternative: an hourglass emoji.
- **Q2. Who edits root `README.md`.** product-dev may not write there today. **Recommended:** add root `README.md` to product-dev's allowed paths in the same agent edit as the standing rule. Alternative: the orchestrator makes the 2-line edit.
- **Q3. Stale linked guides.** `docs/flashing.md` still says `flash.sh` is "planned, not built". `commissioning.md` / `flashing.md` keep TBDs that 023 B / 024 B already answer: the board id, the `--fctry` / `--first` rule and the discriminator line. **Recommended:** fix only those, from the committed Part B files, in the same pass, so the cookbook does not link to wrong text. The rest of the re-sync stays at 025 final. Alternative: leave them until the re-sync.
- **Q4. Before v1.0.1** there is no release folder. **Recommended:** the final flow only, with tags, as you decided. Alternative: a short "build from source" note.
