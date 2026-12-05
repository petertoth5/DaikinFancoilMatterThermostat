---
title: Productization (production track)
type: concept
sources: ["MAX485-M_EN_10035508.pdf", "EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf", "Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf", "20261128_184923.jpg", "20261128_185009.jpg", "DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf", "DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d"]
updated: 2026-12-05
---

# Productization (production track)

**Provenance of this page:** unless stated otherwise, the content is the architect's productization proposal of 2026-11-30, approved by the user on 2026-11-30 (the user picked the recommended option everywhere). It is session material relayed by the orchestrator, **not in raw**. Facts from the orchestrator's local inspection are labelled *(local inspection)*; facts about third-party tools / services are labelled *(external)*; derived statements are marked *(inferred)*.

## Goal / scope
- Turn the working node into a reproducible small product: release packaging, per-device commissioning data, labels, docs, hardware / BOM / wiring, enclosure.
- **Hobby / small batch. Explicitly not certified and not audited** (no Matter certification, no safety / EMC approval).
- **Separate track** (tag `production` in [log.md](../log.md), own section and start prompt in `RESUME.md`, PD9). It sits next to:
  - the SW firmware work ([[concepts/firmware-architecture]]), which it does not change except through gated phases P1 / P2 below;
  - the hw-power track ([[concepts/node-power-supply]]), whose decision (location + supply) it consumes.
- Production firmware candidate: `9f5edea` (`wip/021b-fixes`), treated as such by the user 2026-11-30; **still untested on hardware** (built, not flashed; [[concepts/firmware-architecture]] s7 / s8).
- Work with the current MAX485-M now and keep the 3.3 V (MAX3485) option open. New board types must be easy to add (user, 2026-11-30). Recorded as **D23 amended 2026-11-30** in [[concepts/firmware-architecture]] s6 (MAX485-M = current build module; MAX3485 = kept 3.3 V option, no longer the committed deployment module).

## Approved plan (A–G)

### A. Folder structure
- `production/`:
  - `README.md`.
  - `flash.sh`: one command; refuses to run until the user types an `AB-OFF` confirmation (A/B disconnected). `--first` = erase + bins + fctry; `--update` = no erase.
  - `provision.sh`: per device fctry.bin, codes, label, one `devices.csv` row.
  - `releases/vX.Y.Z/`: bins, ~~`flash_args` / `flash_args.first`~~ one `flash_args` per variant (spec 023 V4, approved 2026-11-30; differs from this plan's two files, see "Task specs 023–027"), `manifest.json` (version, git hash, board id, sha256, IDF / esp_matter versions), `RELEASE-NOTES.md`. Release bins are in git (PD8).
  - `devices/`: **git-ignored secrets** (fctry.bin, codes, QR PNG).
  - `devices.csv`: in git, no secrets.
  - `labels/label-template.svg`.
- Elsewhere:
  - `CHANGELOG.md`.
  - `docs/`: user-guide, installer-guide, commissioning, flashing; `docs/hardware/BOM.md` + `wiring.md` + `wiring.yml` (WireViz). ~~The existing `docs/BOM.md` moves to `docs/hardware/`. **Wiki follow-up:** spec 026 will `git mv docs/BOM.md docs/hardware/BOM.md`; when 026 lands, the wiki references to `docs/BOM.md` ([[concepts/firmware-architecture]] s1 roadmap item 4 and the s8 D23 note) must be updated to the new path.~~ **Done 2026-12-01** (026 partial, session fact relayed by the orchestrator, not in raw): `git mv docs/BOM.md docs/hardware/BOM.md` ~~is a staged rename in the working tree, **not yet committed**~~ is committed in `abd6f55` (pushed to origin/main 2026-12-01); the wiki references ([[concepts/firmware-architecture]] s1 roadmap item 4, s8 D23 note, `index.md`) now point to `docs/hardware/BOM.md`. ~~`git log --follow` on the new path works only after the commit.~~ `git log --follow` on the new path shows the old history (026 acceptance 1, Status below).
  - `hardware/boards/<id>/board.md`; `hardware/rs485/max485-m.md` + `max3485.md`.
  - `enclosure/dmt-case.scad` + `params/<board>-<module>.scad` + `stl/`.
  - `firmware/matter/version.txt`; `firmware/matter/boards/<id>/sdkconfig.board` (board overlay); `tools/make_release.sh`.
- Board variant = sdkconfig overlay + hardware page. The RS485 module type needs no firmware change (PR10, [[concepts/firmware-architecture]] s6).
- Changing a pin overlay counts as **bus-touching** and needs a `firmware-reviewer` pass.

### B. Commissioning
- **Per-device unique passcode + discriminator** in a factory NVS partition `fctry` at **0x16000, size 0x6000**, in the free gap of the current partition table (PD2, PD4).
- Current state *(local inspection by the orchestrator 2026-11-30 in `~/dmt-021b-fix` at `9f5edea`, not in raw)*:
  - `partitions.csv`: nvs 0x9000 / 0xC000, phy_init 0x15000 / 0x1000, factory app 0x20000 / 0x400000.
  - sdkconfig: `EXAMPLE_COMMISSIONABLE_DATA_PROVIDER=y`, `ENABLE_TEST_SETUP_PARAMS=y` (20202021 / 3840), `EXAMPLE_DAC_PROVIDER=y`, `NONE_DEVICE_INFO_PROVIDER=y`, `CHIP_FACTORY_NAMESPACE_PARTITION_LABEL="nvs"`.
  - The gap claim: nvs ends at 0x15000 (0x9000 + 0xC000) *(inferred)*. ~~the phy partition size was not relayed, so the phy end vs 0x16000 is **not checked on the wiki** (open question Q1).~~ **Q1 answered 2026-11-30** *(local inspection, not in raw)*: `partitions.csv` has `phy_init 0x15000 size 0x1000`, ending at 0x16000, so **0x16000–0x1FFFF is free**. Checked by the orchestrator in `~/dmt-021b-fix` at `9f5edea` and by the architect on `main`; spec 024 step A0.1 re-checks it on the merged tree (and stops if anything lies in 0x16000–0x1BFFF, `tasks/024-factory-data-qr.md`).
- Target settings (plan B as approved): `ENABLE_ESP32_FACTORY_DATA_PROVIDER=y`, `FACTORY_COMMISSIONABLE_DATA_PROVIDER=y`, ~~`FACTORY_DEVICE_INSTANCE_INFO_PROVIDER=y`~~ (superseded by 024 F3 2026-11-30), partition label `"fctry"`, `ENABLE_TEST_SETUP_PARAMS=n`.
- **Target settings after 024 F3 (narrowed 2026-11-30; user decision F3 "commissioning data only"; table in `tasks/024-factory-data-qr.md` A1; Kconfig file:line = architect code-read of the local esp_matter 1.6.1 / CHIP tree *(external, not in raw; not yet built or run; 024 A0.2a re-checks on the merged tree)*):**
  - `CONFIG_ENABLE_ESP32_FACTORY_DATA_PROVIDER=y`.
  - `CONFIG_FACTORY_COMMISSIONABLE_DATA_PROVIDER=y`, written explicitly.
  - `CONFIG_EXAMPLE_DAC_PROVIDER=y`, **must be written explicitly**: once the factory provider is on, the choice default switches to `FACTORY_PARTITION_DAC_PROVIDER` (esp_matter `components/esp_matter/Kconfig:30-40`). Keeps the shared test DAC (below).
  - `CONFIG_ENABLE_ESP32_DEVICE_INSTANCE_INFO_PROVIDER` not set; `EXAMPLE_DEVICE_INSTANCE_INFO_PROVIDER` stays the choice default (CHIP generic provider, as today).
  - `NONE_DEVICE_INFO_PROVIDER=y` unchanged.
  - `CONFIG_CHIP_FACTORY_NAMESPACE_PARTITION_LABEL="fctry"`.
  - `CONFIG_ENABLE_TEST_SETUP_PARAMS` not set.
  - `CONFIG_USE_TEST_SERIAL_NUMBER` unchanged (default `"TEST_SN"`).
  - Consequence: `fctry` holds the **commissioning data only**; no vendor / product / hardware-version / serial string is added. The local serial `NNN` (PD12; dev boards 900+, F4) is only on the label and in `devices.csv`, not in `fctry`, and the node does not report it.
  - **TBD (024 A0.2c2):** the serial a controller shows is expected to stay `"TEST_SN"` *(inferred from the Kconfig help text; not checked)*.
  - **TBD (024 A0.2c3):** verify that no runtime-written `chip-factory` key lives in `nvs` today, so moving the factory-namespace label to `fctry` does not hide one (spec 024 stops if one exists).
- Keep the **shared test DAC** and VID/PID **0xFFF1 / 0x8000**. Per the architect, the esp_matter 1.6.1 Kconfig allows this combination (code reading, *not yet run on a device*).
- Generator (PD3): own script using IDF-bundled tools only (`nvs_partition_gen.py`, the IDF Python env); no esp-matter-mfg-tool; chip-cert not needed while the test DAC is kept.
- Label (PD11): QR + 11-digit manual code + serial + fw version on a paper sticker in a case recess, plus a card copy.
- Factory reset: BOOT held 5 s (D6; **untested on a device**, [[concepts/firmware-architecture]] s8) erases the fabrics, keeps fctry.
- **New hazard** *(inferred)*: BOOT held during power-up = download mode; the MAX485-M driver may stay enabled on a wired bus (OS2 boot-window risk, [[concepts/firmware-architecture]] s4). The user guide must say: **press BOOT only while the node is running.**
- **Safety finding: factory reset restarts with BOOT held (2026-11-30; *inferred*, open; architect finding in spec 024, relayed by the orchestrator, not in raw):** `reset_button.c` calls the factory-reset action at 5 s **while BOOT (GPIO0) is still held**, so the restart happens with GPIO0 low.
  - **TBD:** whether that software restart re-samples the GPIO0 strapping pin and enters download mode, with the MAX485-M driver possibly enabled on a wired bus (OS2). Measured on the bench by spec 024 **T1.5** (first D6 run on a device, A/B disconnected).
  - **Provisional rule until T1.5:** every factory reset is done **with A/B disconnected** (also in the `RESUME.md` hard rules, marked provisional).
  - If T1.5 ends in download mode: a small **separate firmware fix** is needed (trigger the reset on BOOT release instead of at 5 s while held); spec 024 F6 escalates it. Also an open item in [[concepts/firmware-architecture]] s8.
- Flash encryption / secure boot: **deferred explicitly** (PD5). OTA: out of scope (it would need a repartition + erase + re-commissioning; PD4).
- **Unit 001** (the existing board, PD12): add fctry without erase (writes 0x8000, 0x16000, 0x20000); the fabric should survive *(inferred, verify on the bench)*; only after 021b acceptance.

### C. End-to-end process (8 steps)
1. `make_release`.
2. `provision`.
3. Flash with A/B off.
4. Label.
5. Bench self-test: boot line, fw, codes match the label, D6 reset, silence with A/B open.
6. Site install per the hard rules (`RESUME.md`) + hw-power ([[concepts/node-power-supply]]).
7. Commission by QR (SmartThings, [[concepts/dev-environment]]).
8. User-guide checks.

### D. Hardware / BOM
- **Current build:** YD board ([[entities/yd-esp32-s3-coreboard]]) + MAX485-M ([[entities/max485]]) at **3.3 V**, outside the chip's 5 V ±5 % supply rating ([[sources/max485-datasheet]] p2) if U1 is a 5 V part *(inferred; OS4 / PR10)*. Wiring per [[concepts/firmware-architecture]] s4: GPIO5 -> DI, RO direct to GPIO4, GPIO6 -> DE + /RE with a single 10k to GND, A/B crossed, R7 120 Ω fitted. Power per [[concepts/node-power-supply]] (**not decided**).
- **3.3 V variant:** MAX3485 module kept as an option, same wiring, no firmware change. Per **D23 amended 2026-11-30** (user: "Currently we are working with the MAX485 board, there is no 3.3V compatible one. Work with this currently, keep the 3.3V option."; [[concepts/firmware-architecture]] s6): the MAX485-M is the current build module, the MAX3485 module is a kept 3.3 V option and no longer the committed deployment module.
- **No soldering:** a screw-terminal breakout for the board (fit to confirm), the 10k between terminals, Dupont leads, a pluggable 2-pole A/B terminal at the case wall.
  - *Note 2026-12-01:* this "no soldering" requirement (plan D, and 027 req 1 "without glue or soldering" in `tasks/027`, not edited here) was based on the user statement of 2026-11-28 "cannot solder". **Corrected 2026-12-01 (user, chat, relayed by the orchestrator, not in raw): can solder, not preferred.** So it is now a **preference**, not a hard constraint. The plan D / 027 text is unchanged; changing the spec text would need the architect + user approval. No decision changed (PD1–PD13, D-P1..D-P5 stand). See [[concepts/node-power-supply]] (Soldering correction).
- **User measurements needed:** board outline, holes, USB / BOOT / RST / LED positions, module dimensions, MAX3485 product choice.

### E. Enclosure (PD7)
- OpenSCAD, parametric.
- Antenna end at a wall, away from metal. Vents (≈ 1 W).
- Label recess ≥ 25 × 25 mm, BOOT pin-hole, LED window, cable entries + strain relief.
- **Never mains inside the printed case** (not flame-rated). PETG / ASA, not PLA.
- Fit-test print, then RSSI with the lid closed (target better than −70 dBm).
- **Placement decided (D-P1, user 2026-12-01; not in raw): option 4 = 3D-printed surface case next to / below the [[entities/ekwhctrl1]] panel.** Spec 027 scope unchanged.
  - Options evaluated by the architect 2026-12-01 (proposal, relayed by the orchestrator, not in raw): **3a** spacer between the panel base plate and the front unit — not recommended: likely on-board room sensor in the panel housing + ≈ 1 W node heat, antenna behind the panel PCB, field-wire slack vs the never-touch rule ("+ A B -" / CP end on the front unit) *(architect reasoning, inferred)*; **3b** frame behind the whole panel; **4** surface case; **5** separate flush box nearby. Ranking: 4, 5, 3b, 3a.
  - Raw support for the 3a concerns (captured 2026-12-01): the panel has a built-in temperature / humidity sensor *(inferred from "ot" / "oh" offsets, [[sources/n420250a-installation-manual]] p17–18, and regs 18 T_AIR / 20 RH / 105 bit 13 "On-board sensor failure", [[sources/ekwhctrl-modbus-quick-reference-r03]] pp6–7)*; the terminal block is likely on the rear of the front unit *(inferred, medium, N420250A p12 figure)*; the panel must be installed "away from … heat sources" (N420250A p11, no distance given), relevant to how close the case sits *(inferred)*.
  - **No manufacturer CAD / dimension drawing** was found (architect web search 2026-12-01, *external*), and N420250A contains **no dimensions or dimension drawing** ([[sources/n420250a-installation-manual]]). The panel geometry comes from the user's measurements (worksheet W11, D-P3).
  - **Panel photos 2026-11-28 (captured 2026-12-01, [[sources/ekwhctrl1-panel-photos-2026-11-28]]; `datasheet-reader`, images read visually):** they **inform** but do **not fill** the worksheet (values are "read from photo" or "scaled estimate", not measurements; spec 027's fact rule needs measured values). Informed rows: W11.2 base width ≈ 100 mm ± 3 mm (read from photo; height scaled ≈ 55–60 mm, low); W11.3 two screws in opposing slots (agrees with N420250A p11); W11.4 top-centre window (scaled ≈ 40 x 14 mm, low); W11.5 catches / slots on the bottom rim (receivers for the teeth, inferred); W11.6 terminal strip on the rear of the **front unit**, 10 positions (photo-confirms the 3a concern above); W11.7 slack ≈ 8–10 cm (estimate, low); W11.8 slot groups in the base top / bottom walls, a silver metal part beside the strip; W11.9 **no bottom or side cable entry on the base**, knockout outlines not opened; W6.11 round box / hole suggested (low-medium). **The user must still measure the required rows W6.12, W11.1, W11.4–W11.9** (W11.2 width only partly read; W6.12 and W11.1 not shown / not determinable).
  - N420250A p4 forbids modifying / tampering with the appliance ([[sources/n420250a-installation-manual]] p4 §1.1); option 4 leaves the panel unmodified *(inferred)*.
- **Case V3.0 (Fusion 360; added to raw by the user 2026-12-05, [[sources/case-v3-0-fusion]]):** a sliding two-part case: "Box" sled (front plate, floor, side walls with a full-height card slot) + "Lid" sleeve; assembled outer 71.8 x 45.65 x 115 mm, inner 51 x 35.65 x 111 mm *(measured from mesh)*. Openings only in the Lid: hex vent field (≈ 2837 mm²), 15 x 15 mm hole, 51 x 11 mm top slot *(measured from mesh)*.
  - **User 2026-12-05 (AskUserQuestion, relayed by the orchestrator, not in raw):** "This is the state of the art case for now. This will be iterated and refined in the future if needed." -> V3.0 is the **current enclosure design**. The 15 x 15 hole = **USB-C "COM" power plug entry** (consistent with the D-P5 default); the 51 x 11 top slot = **wire entry** (A/B lead and other wires); the card slot holds a **carrier plate** carrying both the YD board and the MAX485-M (≈ 51 mm wide max, ≤ 1.75 mm thick, *inferred from the slot*; design / material open); the missing 027 features are planned for the **next version**.
  - **Open (not concluded here):** whether V3.0 (Fusion 360) **replaces PD7 (OpenSCAD)** and the 027 deliverables (`enclosure/dmt-case.scad`, params files, `stl/`), or whether a **027 amendment** is needed. Needs the architect + user approval. Until then PD7 and spec 027 stand as written. *(Recorded tension, not a source conflict: PD7 / 027 say OpenSCAD; the user's current design is a Fusion 360 model.)*
  - **Case V3.0 vs 027** (requirement numbers from `tasks/027-enclosure.md` "Requirements"; geometry *measured from mesh*, roles *user 2026-12-05*):

    | 027 item | V3.0 | Verdict |
    |---|---|---|
    | R1 standoffs / clips, no glue / solder | carrier plate in the card slot | fit in principle; carrier details open |
    | R2 antenna end at a wall | not determinable from the model | cannot tell |
    | R3 vents (≈ 1 W) | hex vent field ≈ 2837 mm² + top slot | present; adequacy unjudged (no area criterion in the wiki) |
    | R4 label recess ≥ 25 x 25 | none | missing (next version) |
    | R5 BOOT pin-hole + text | none | missing (next version) |
    | R5 / E3 no RST hole | no RST hole | fit |
    | R6 LED window | none | missing (next version) |
    | R7 USB-C COM entry | 15 x 15 hole | present (user) |
    | R7 A/B pluggable terminal at the wall | top wire slot only, no terminal opening | missing (next version) |
    | R7 strain relief | none | missing (next version) |
    | R8 never mains inside | no mains feature in the model | rule unchanged; still applies |
    | R9 lid: screws or snap | snap fit (bump / recess) | allowed by R9; differs from the E3 recommendation (two screws) |
    | Material PETG / ASA (E above) | no metadata | cannot tell |
    | D-P1 option 4 surface case | stand-alone case | consistent in kind; no wall-mount fixing, no defined wall face |
    | Board / module fit (W1 / W2) | inner 51 x 35.65 x 111 | cannot be decided (W1 / W2 empty) |

  - **Hard safety rule unchanged:** never mains inside the printed case (E above, 027 R8).

### F. Docs

| Doc | Audience |
|---|---|
| user-guide | end user (daily use, factory reset, BOOT warning) |
| installer-guide (hard rules first) | installer (wiring, power, A/B with mains off) |
| commissioning | whoever adds the node to the controller (QR / manual code) |
| flashing | maintainer (`flash.sh`, A/B off) |
| BOM / wiring (`docs/hardware/`) | builder |
| RELEASE-NOTES / CHANGELOG | maintainer, user |

Markdown; PDF later, optional. The audience column is the orchestrator's relay of the architect table, condensed *(wording inferred)*.

### G. Phases

| Phase | Content | Gate | Checks |
|---|---|---|---|
| P1 | release packaging + board profile + bin rename `dmt-matter-bus` (fixes 020 reviewer minor (4), the OS5 hazard "SIM/BUS same bin name") | 021b on-site acceptance + merge | build-verifier + firmware-reviewer |
| P2 | factory data + QR | P1 | build-verifier + firmware-reviewer (boot order / early DE hold unchanged); host tests for the verifier / base38 / Verhoeff |
| P3 | docs | drafts now, finalised after P2 | — |
| P4 | hardware / BOM / wiring | partly now; finished after the user's measurements + the hw-power decision + the MAX3485 choice | — |
| P5 | enclosure | after P4 + the hw-power location | — |

## Decisions PD1–PD13 (user, 2026-11-30, all as recommended; not in raw)
- **PD1** Folder `production/` with `releases/`.
- **PD2** Per-device unique codes in fctry; keep the test DAC.
- **PD3** Generator = own script using IDF-bundled tools only (`nvs_partition_gen.py`, the IDF Python env); no esp-matter-mfg-tool; chip-cert not needed while the test DAC is kept.
- **PD4** fctry in the 0x16000 gap without erase; no repartition / OTA now.
- **PD5** Flash encryption / secure boot deferred.
- **PD6** Wiring = markdown pin table + WireViz (host tool from PyPI *(external)*, used only for docs rendering; user-approved); no KiCad unless a custom PCB ever comes.
- **PD7** Enclosure = OpenSCAD. *(2026-12-05: the user's current case design V3.0 is a Fusion 360 model, [[sources/case-v3-0-fusion]]; whether it replaces PD7 / the 027 deliverables or 027 is amended is **open**, architect + user; PD7 stands until then. See E.)*
- **PD8** Release bins in git.
- **PD9** Own wiki page (this one) + log tag `production` + own RESUME section.
- **PD10** Keep `wip/021b-fixes` until on-site acceptance, then merge and tag `v1.0.0`.
- **PD11** Paper QR sticker in a recess + card.
- **PD12** Provision unit 001 after acceptance.
- **PD13** A new `product-dev` agent writes `production/`, `docs/`, `hardware/`, `enclosure/`; `firmware-dev` keeps `firmware/` only. ~~The agent definition is **not yet created**.~~ **Done 2026-11-30** (orchestrator, user-approved; session fact, not in raw): `.claude/agents/product-dev.md`, registered in the orchestrator's Agent list and team table and in `.claude/agents/README.md`; writes `production/`, `docs/`, `hardware/`, `enclosure/` and `CHANGELOG.md`, never `firmware/`. Agent changes take effect in a **new session**.
- Also recorded (user, 2026-11-30): `9f5edea` = production firmware candidate (untested on hardware); work with the MAX485 now, keep the 3.3 V option; new board types must be easy to add.

## Decisions D-P1–D-P5 (user, 2026-12-01, AskUserQuestion; relayed by the orchestrator, not in raw)
- **D-P1 Enclosure placement = option 4:** printed surface case next to / below the EKWHCTRL1 panel; spec 027 scope unchanged (E above). Also recorded as the node **location** in [[concepts/node-power-supply]] Decisions.
- **D-P2 No thermal pre-test** (no 027 step P10).
- **D-P3 Worksheet: all proposed rows added:** W11.1–W11.9 (EKWHCTRL1 panel housing, with a W11 safety preamble) and W6.11–W6.14. **Required for option 4 (8):** W6.12, W11.1, W11.4, W11.5, W11.6, W11.7, W11.8, W11.9. **Optional (5, kept for options 3 / 5):** W6.11, W6.13, W6.14, W11.2, W11.3. Spec: `tasks/026-hardware-bom-wiring.md` "Amendment 2026-12-01: panel measurement rows (user D-P1..D-P3)" (architect); implemented by `product-dev` in `docs/hardware/measurement-worksheet.md` (+34 lines, additions only; the orchestrator verified each ID once, 0 removed lines; row IDs and the required / optional split re-checked by the wiki-keeper, *local inspection* 2026-12-01). ~~**Not committed yet.**~~ Committed in `2f32d97` (W6.15 + re-labels in `eab11d3`) and pushed (2026-12-05, *local inspection* via git).
- **D-P4** The user added both Daikin PDFs to raw: [[sources/n420250a-installation-manual]] and [[sources/ekwhctrl-modbus-quick-reference-r03]] (captured 2026-12-01).
- **D-P5 027 gate interpretation:** spec 027 waits for **the hw-power location (decided: D-P1 option 4) + the filled measurement worksheet**; the hw-power **supply option is not a gate** for 027. The power-cable entry stays a **parameter**, default **USB-C "COM"**, until the hw-power supply option is chosen. Resolves the gate ambiguity recorded under Gates below.
- **Cross-reference (hw-power, user 2026-12-01, not in raw):** the hw-power **supply architecture is decided** ([[concepts/node-power-supply]] Decisions H2): a flush USB charging insert in a **new flush box beside the panel**, USB-A-to-C cable to the node's COM port; insert product and feed source still open (site checks). Consumers here: BOM (P4 / 026) and the installer guide. 027 power entry stays the default **USB-C COM**; **D-P5 unchanged**.

## Task specs 023–027 (architect; approved by the user 2026-11-30; session facts, not in raw)

| Spec | Phase | Content | Gate (as approved) |
|---|---|---|---|
| `tasks/023-release-packaging-board-profile.md` | P1 | release packaging + board profile | 021b on-site acceptance + merge |
| `tasks/024-factory-data-qr.md` | P2 | factory data (fctry) + QR | 021b on-site acceptance + merge (and P1) |
| `tasks/025-product-docs.md` | P3 | product docs | may start now (drafts) |
| `tasks/026-hardware-bom-wiring.md` | P4 | hardware / BOM / wiring | partial may start now; final after the user's measurements + the hw-power decision |
| `tasks/027-enclosure.md` | P5 | enclosure | after the user's measurements + the hw-power decision (interpreted by D-P5, user 2026-12-01: location (D-P1) + filled worksheet; supply option not a gate) |

User decisions on the specs (2026-11-30):
- **024 F1:** `qrencode` approved as a **host tool for the label image only**; never a web QR generator.
- **024 F3:** commissioning data only for now; **no vendor / product / hardware-version strings** yet. Narrows the B target settings (see "Target settings after 024 F3" in B).
- **023 V1:** tag **`v1.0.0`** on the merge of the accepted 021b fixes; `version.txt` = **1.0.1**; first release folder **`v1.0.1`**; P2 = **`v1.1.0`**.
- All other spec decisions accepted as recommended: 023 V2–V5, 024 F2 / F4–F6, 025 D1–D3, 026 H1–H4, 027 E1–E3. Notable:
  - **024 F2:** the full bench plan (T1.5–T1.6) is run; unit 001 is **re-paired in SmartThings** (the current SmartThings entry is lost).
  - **024 F4:** dev boards get serials **900+**.
  - **023 V4:** **one `flash_args` file** per variant (the erase is a `flash.sh` mode). This **differs from plan A** (`flash_args` + `flash_args.first`); the approved spec decision supersedes plan A on this point.
  - **024 F6:** no firmware change now for the BOOT-reset timing; T1.5 measures it (see B, safety finding).

## Gates
- **Spec gates as approved 2026-11-30:** 023 / 024 wait for the 021b on-site acceptance + merge; 025 and 026-partial may start now; 026-final / 027 wait for the user's measurements + the hw-power decision. (For 027 interpreted by D-P5 2026-12-01: location + filled worksheet, supply option not a gate; see below.)
- P1 starts only after **021b on-site acceptance + merge** of `wip/021b-fixes` (PD10; [[concepts/firmware-architecture]] s7 / s8).
- P2 starts only after P1.
- Unit 001 provisioning only after 021b acceptance (PD12).
- P3 final only after P2; P4 final only after user measurements + hw-power decision + MAX3485 choice; P5 only after P4 + hw-power location. (Plan wording; the approved spec gates above name only the user's measurements + the hw-power decision for 026-final / 027, consistent with the MAX3485 now being an option, D23 amended 2026-11-30 *(inferred)*.)
- Any pin-overlay change = bus-touching -> `firmware-reviewer`.
- **027 gate after D-P1 (2026-12-01, recorded fact):** the hw-power **location** part is decided (user chose placement option 4: at the panel, surface case beside / below it; [[concepts/node-power-supply]] Decisions), so the "hw-power location decided" condition of the P5 gate is met. Still open for 026-final / 027: the user's filled worksheet **including the required W6.12 and W11.1, W11.4–W11.9 rows**, and the hw-power **supply option** (A–E, open in the hw-power track). ~~Whether 027 needs the supply choice or only the location is not stated in the gate wording above (plan: "P5 only after P4 + hw-power location"; spec gate: "measurements + the hw-power decision") *(open)*.~~ **Resolved by D-P5 (user, 2026-12-01, AskUserQuestion, not in raw):** 027 waits for the location (met, D-P1) + the filled worksheet only; the supply option is **not** a gate for 027; the power-cable entry is a 027 parameter, default USB-C "COM", until the supply option is chosen. D-P5 covers 027 only; the 026-final gate wording above is not changed by it.
- All flashing per the hard rules in `RESUME.md` (A/B disconnected, mains off for (dis)connecting).

## Risks / open items
- MAX485-M at 3.3 V is out of spec ([[sources/max485-datasheet]] p2; *inferred* for U1).
- `9f5edea` is untested on hardware.
- Controller behaviour with uncertified devices may change *(external)*.
- Google Home needs a developer-console project for uncertified devices *(external)*.
- Fabric survival across the partition-table change (unit 001) is unverified.
- D6 factory reset is untested on a device.
- Screw-terminal breakout fit and Dupont reliability.
- Dimensions / power ~~/ location~~ open (hw-power, [[concepts/node-power-supply]]); location decided 2026-12-01 (D-P1). No manufacturer dimension drawing exists in raw (N420250A has none).
- Panel heat / sensor coupling of a case beside the panel: no thermal pre-test (D-P2); N420250A gives no minimum distance from heat sources *(open)*.
- Node GND to "-" and the `gap_bytes` origin (PR13) open ([[concepts/bus-topology]], [[concepts/firmware-architecture]] s6 / s8); re-run D.9x with the final supply.
- The secrets backup policy (paper labels + `devices/`) is the user's responsibility.
- ~~Q1 (open, for the caller): phy partition size at 0x15000 (does it end at or before 0x16000?). Not relayed; check before P2.~~ **Answered 2026-11-30:** phy_init ends at 0x16000; 0x16000–0x1FFFF free (B above); 024 A0.1 re-checks on the merged tree.
- **Open (safety, *inferred*):** factory reset restarts with GPIO0 held low -> possible download mode with the MAX485-M driver enabled on a wired bus; factory reset only with A/B disconnected until 024 T1.5 (B above).
- Unit 001 loses its SmartThings entry with the full bench plan (024 F2) and must be re-paired.
- **Case V3.0 open questions (2026-12-05, [[sources/case-v3-0-fusion]]):** PD7 (OpenSCAD) vs the Fusion 360 design / 027 amendment (architect + user); carrier plate design + material; antenna orientation in the slot; wall fixing and which face goes to the wall; print material; snap vs screws (E3); fit vs the W1 / W2 measurements; parameters (the user could export the Fusion user parameters or a STEP; the F3D is not readable with the installed tools). Gaps vs 027: R4, R5 (pin-hole + text), R6, R7 (A/B terminal, strain relief), wall mount — planned for the next version (user 2026-12-05).

## Status
- 2026-11-30: plan approved (A–G, PD1–PD13). ~~Architect is writing the specs P1–P5. `product-dev` agent not yet created.~~ No production files exist yet. Nothing flashed.
- 2026-11-30 (later): specs 023–027 written by the architect and **approved by the user** (decisions above); **`product-dev` agent created** (PD13 done; active from a new session); Q1 answered; reset-button safety finding recorded (open); D23 amended (MAX485-M = current build). Next: in a new session `product-dev` drafts 025 (docs) and 026-partial (BOM / wiring / measurement worksheet), each followed by an orchestrator check; then the user fills the measurement worksheet; 023 / 024 after the 021b acceptance + merge.
- 2026-12-01 (session facts relayed by the orchestrator, not in raw; nothing flashed):
  - **Committed by the user on `main`** (~~not pushed~~ **pushed to origin/main 2026-12-01**, below): `bedc52b` (025 draft docs); `abd6f55` (026 partial, incl. the `git mv docs/BOM.md docs/hardware/BOM.md`; `git log --follow` shows the old history, so **026 acceptance 1 is met**); `c931f6f` (wiki + `RESUME.md`). ~~all files uncommitted in the working tree~~
  - ~~**Uncommitted (awaiting the user's go):** `docs/hardware/wiring.svg`, `docs/hardware/wiring-max3485.svg` and the small `docs/hardware/wiring.md` edit (render below).~~ **Committed:** `8f75523` (rendered wiring SVGs + `wiring.md` edit + wiki / `RESUME.md`; on `main`, ~~not pushed~~ pushed 2026-12-01).
  - **Pushed (user request, 2026-12-01; session fact relayed by the orchestrator, not in raw):** all production-track commits `bedc52b`, `abd6f55`, `c931f6f`, `8f75523`, `4031b0c` (user decision on the 5 s reset wording, wiki + `RESUME.md`) are on origin/main (push `ede8e2f..4031b0c`).
  - **025 draft written** by `product-dev`: `docs/user-guide.md`, `docs/installer-guide.md`, `docs/commissioning.md`, `docs/flashing.md`, `production/RELEASE-NOTES.template.md`, root `CHANGELOG.md`. Values that depend on 023 / 024 / hw-power / 022 stay `TBD (<source>)`. **Orchestrator fact check:** all 11 installer-guide hard rules pass line by line against the `RESUME.md` hard rules and the cited wiki anchors.
    - Re-sync items: the fallback "panel works alone" is cited to the 025 spec in the draft; its source is spec 022 F.3 (`tasks/022`, line 148) and the citation is to be switched at re-sync. The boot-line strings `writes=matter` / `writes=none` were taken from `RESUME.md` and are to be grepped against the code at re-sync.
    - `docs/production/install-checklist.md` does not exist, because spec 022 is not approved (I1–I5 open); the 025 links to it stay `TBD (022)`, and the 025 final also depends on 022.
    - Kept: the user guide shows "today's code: 5 s" next to `TBD (024 T1.5)`, because spec 025 itself says "(today's code: 5 s)". ~~(open for the user to confirm)~~ **Decided (user, 2026-12-01; session decision, not in raw):** keep the wording "today's code: 5 s" next to `TBD (024 T1.5)` in `docs/user-guide.md` (factory-reset hold time), as spec 025 asks; revisited at the 025 re-sync after 024 T1.5.
  - **026 partial written** by `product-dev`: staged rename (committed in `abd6f55`) `docs/BOM.md` -> `docs/hardware/BOM.md` (sections 1–4 unchanged; new section 5 "Product build (per unit)" with 5.1 MAX485-M and 5.2 MAX3485; one intro note); new `docs/hardware/wiring.md`, `wiring.yml`, `wiring-max3485.yml`, `measurement-worksheet.md`, `hardware/README.md`, `hardware/boards/yd-esp32-s3-n16r8/board.md`, `hardware/rs485/max485-m.md`, `hardware/rs485/max3485.md`.
    - **Orchestrator check:** both pin tables and both YAML files line by line against [[concepts/firmware-architecture]] s4 (on-site wiring amended 2026-11-28) and s8 "Wiring": **PASS**.
    - ~~`firmware-reviewer` H3 pass: pending~~ **`firmware-reviewer` H3 pass done (2026-12-01)** on the 026 pin tables and both WireViz YAML files. Verdict: **approved for a builder after the should-fixes; no blocker.** The pins match the wiki and the firmware Kconfig defaults (TX 5 / RX 4 / DE 6 in `firmware/main/Kconfig.projbuild` and the matter sdkconfigs; reviewer's code-read, not in raw). Nothing from the avoid list is used.
      - Should-fixes applied by `product-dev` and verified by the orchestrator: (1) RST rule, plus the rule "no flash / BOOT / RST with A/B wired" copied from `RESUME.md`; (2) BOOT wording no weaker than `RESUME.md` (rule 3 + 3a + factory-reset rule 8, also in `board.md`); (3) OS5 rule added; (4) M1 pin numbers marked as drawing order, not the physical header (physical order TBD, worksheet W2 / W3); (5) "R1 pull-up only" and "panel has none" marked *(inferred)*, plus "do not add an external RO pull-up or divider".
      - Nits also applied: "J1-1 or J1-2 (one wire)"; "no other external resistor on GPIO4 / 5 / 6, A or B"; process note removed; MAX3485 fixed 120 Ω note.
      - Reviewer nit 6 ("no PE source in the wiki") was wrong: [[concepts/node-power-supply]] s4 Risks "Floating GND" says "never tie it to PE". The docs citation now names that section. No conflict in the wiki.
      - Orchestrator verification after the fixes: both YAML files keep 12 identical connections; the PyYAML reference check passes. ~~SVG render still pending (below).~~ SVGs rendered 2026-12-01 (below).
    - ~~**SVG render not done:** WireViz and Graphviz are not installed (026 acceptance 3 open; user action: `sudo apt install graphviz; pipx install wireviz; wireviz docs/hardware/wiring.yml; wireviz docs/hardware/wiring-max3485.yml`). The YAML passed only a PyYAML parse and reference check; two syntax assumptions to confirm at the first render: flow-style connection sets and `category: bundle`.~~
    - **SVGs rendered (2026-12-01):** the user installed WireViz 0.4.1 and Graphviz 2.43.0; `product-dev` rendered `docs/hardware/wiring.svg` and `docs/hardware/wiring-max3485.svg`. WireViz accepted the YAML unchanged, so both syntax assumptions (flow-style connection sets, `category: bundle`) are **confirmed**. The extra outputs (.png, .html, .bom.tsv) were deleted; a second render was byte-identical (md5sum OK). `wiring.md` now links the SVGs as generated (H1). Orchestrator check: CP "DO NOT CONNECT", the 10 kΩ resistor and the crossed-pair note are present in both SVGs; the YAML is unchanged. **026 acceptance 3 is met.** ~~SVGs + `wiring.md` edit uncommitted.~~ Committed in `8f75523`.
    - Deviations accepted by the orchestrator as within the spec's intent: worksheet rows **W9** (pluggable 2-pole terminal outline) and **W10** (USB-C / power plug body, lid screw size), added because spec 027 requirements 7 and 9 need them (026 acceptance 5); rules-box rule 8 "factory reset only with A/B disconnected until 024 T1.5" (from the `RESUME.md` hard rules, B above).
    - Spec 027 names no parameters, so the worksheet consumers are "027 req N" with parameter names `TBD (027)`.
  - **The user's measurement worksheet is ready** at `docs/hardware/measurement-worksheet.md`.
  - **Later 2026-12-01:** user decisions D-P1–D-P4 (above): placement option 4 decided, no thermal pre-test, worksheet extended with W11.1–W11.9 and W6.11–W6.14 (026 amendment by the architect, rows by `product-dev`, orchestrator-verified; ~~**not committed**~~ committed and pushed, see 2026-12-05), both Daikin PDFs added to raw and captured. SW-track items from the quick reference (FC03 ≤ 3, 150 ms, regs 18 / 20, 198 / 199) are flagged on [[concepts/bus-topology]] and [[concepts/modbus-rs485-link]]; relay to the SW track pending (the user decides when).
- 2026-12-05 (status check; orchestrator *local inspection* via git, not in raw; nothing flashed): all production-track work through `eab11d3` is committed and pushed (`main` == `origin/main` at `eab11d3`): `4260437` (Daikin N420250A-06, Modbus quick reference r03, panel photos captured), `2f32d97` (worksheet rows W11 / W6.11–W6.14, 026 amendment), `a2c6dba` (027 gate, D-P5), `11373ec` (hw-power wall-box evaluation, H1–H4), `eab11d3` (W6.15 + wall-box re-labels, 026 amendment 2). `docs/hardware/measurement-worksheet.md` is still unfilled (every value and photo cell empty). Gates unchanged: 023 / 024 wait for the 021b on-site acceptance + merge; 026-final / 027 wait for the filled worksheet. No production work possible until the user acts.
- 2026-12-05 (later): the user added the case design **V3.0** to raw (`.3mf` + `.f3d`), captured as [[sources/case-v3-0-fusion]]; user answers recorded in E (current design; 15 x 15 = USB-C COM entry; top slot = wire entry; carrier plate in the card slot; missing 027 features in the next version). The 027 gate is unchanged (filled worksheet); PD7 vs Fusion is open (architect + user). Nothing printed or fit-tested on the wiki record. Status sync + V3.0 capture committed and pushed (f6f7554) (orchestrator, *local inspection* via git 2026-12-05, not in raw).
