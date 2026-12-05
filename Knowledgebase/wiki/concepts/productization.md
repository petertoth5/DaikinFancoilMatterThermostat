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
  - `flash.sh`: one command; ~~refuses to run until the user types an `AB-OFF` confirmation (A/B disconnected).~~ **Superseded by D-P7 (user, 2026-12-05):** no AB-OFF confirmation is asked; "A/B disconnected" is the operator's default precondition (hard rule unchanged), `flash.sh` prints a one-line reminder only. `--first` = erase + bins + fctry; `--update` = no erase.
  - `provision.sh`: per device fctry.bin, codes, label, one `devices.csv` row.
  - `releases/vX.Y.Z/`: bins, ~~`flash_args` / `flash_args.first`~~ one `flash_args` per variant (spec 023 V4, approved 2026-11-30; differs from this plan's two files, see "Task specs 023–027"), `manifest.json` (version, git hash, board id, sha256, IDF / esp_matter versions), `RELEASE-NOTES.md`. Release bins are in git (PD8).
  - `devices/`: **git-ignored secrets** (fctry.bin, codes, QR PNG).
  - `devices.csv`: in git, no secrets.
  - `labels/label-template.svg`.
- Elsewhere:
  - `CHANGELOG.md`.
  - `docs/`: user-guide, installer-guide, commissioning, flashing; `docs/hardware/BOM.md` + `wiring.md` + `wiring.yml` (WireViz). ~~The existing `docs/BOM.md` moves to `docs/hardware/`. **Wiki follow-up:** spec 026 will `git mv docs/BOM.md docs/hardware/BOM.md`; when 026 lands, the wiki references to `docs/BOM.md` ([[concepts/firmware-architecture]] s1 roadmap item 4 and the s8 D23 note) must be updated to the new path.~~ **Done 2026-12-01** (026 partial, session fact relayed by the orchestrator, not in raw): `git mv docs/BOM.md docs/hardware/BOM.md` ~~is a staged rename in the working tree, **not yet committed**~~ is committed in `abd6f55` (pushed to origin/main 2026-12-01); the wiki references ([[concepts/firmware-architecture]] s1 roadmap item 4, s8 D23 note, `index.md`) now point to `docs/hardware/BOM.md`. ~~`git log --follow` on the new path works only after the commit.~~ `git log --follow` on the new path shows the old history (026 acceptance 1, Status below).
  - `hardware/boards/<id>/board.md`; `hardware/rs485/max485-m.md` + `max3485.md`.
  - ~~`enclosure/dmt-case.scad` + `params/<board>-<module>.scad` + `stl/`.~~ **Superseded by D-P10 / D-P11 (user, 2026-12-05):** `enclosure/v<X.Y>/` holds the user's Fusion exports per version (+ README), `enclosure/tools/mesh_check.py` the agent check script; see "Decisions D-P10–D-P13".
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
- **fctry key schema (024 Part B, derived 2026-12-05; session fact relayed by the orchestrator, not in raw; *external*: read from the local CHIP sources, not built or run on a device; to be confirmed by 024 Part A A0.2c):**
  - NVS namespace `chip-factory`; keys: `discriminator` (u32), `iteration-count` (u32 = 1000), `salt` (string = base64 of 32 random bytes), `verifier` (string = base64 of the 97-byte SPAKE2+ w0 || L). **No** `pin-code` key and no vendor / product / hardware-version / serial keys (F3).
  - Citations verified by `firmware-reviewer`: `ESP32Config.cpp:48, 62-65`; `ESP32FactoryDataProvider.cpp:98-152`; the Base64 buffers (45 / 133 bytes) fit the salt / verifier strings exactly.
  - Consequence: the node stores the **verifier, not the passcode**; the passcode exists only in the git-ignored `devices/<serial>/` folder and on the label (QR / manual code). The spec 024 Goal wording "passcode and discriminator" in fctry (and the B bullet above, "per-device unique passcode + discriminator in fctry") is therefore imprecise; **wording fix pending (architect)**. Not a source conflict: same intent, the passcode is represented by its verifier *(inferred)*.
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
- ~~OpenSCAD, parametric.~~ **Superseded by D-P10 (user, 2026-12-05):** the user designs the case in Fusion 360; agents only check the exports ("Decisions D-P10–D-P13").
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
  - ~~**Open (not concluded here):** whether V3.0 (Fusion 360) **replaces PD7 (OpenSCAD)** and the 027 deliverables (`enclosure/dmt-case.scad`, params files, `stl/`), or whether a **027 amendment** is needed. Needs the architect + user approval. Until then PD7 and spec 027 stand as written. *(Recorded tension, not a source conflict: PD7 / 027 say OpenSCAD; the user's current design is a Fusion 360 model.)*~~ **Resolved by D-P10 (user, 2026-12-05):** Fusion 360 replaces OpenSCAD; the OpenSCAD deliverables are dropped; spec `tasks/027` "Amendment 2026-12-05: user's Fusion case V3.0". V3.0 = **fit-test prototype** (R4–R7 missing by design). See "Decisions D-P10–D-P13".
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
    | R9 lid: screws or snap | snap fit (bump / recess) | allowed by R9; differs from the E3 recommendation (two screws); **kept by D-P12** (screws only if the fit test shows the lid comes loose) |
    | Material PETG / ASA (E above) | no metadata | cannot tell |
    | D-P1 option 4 surface case | stand-alone case | consistent in kind; no wall-mount fixing, no defined wall face |
    | Board / module fit (W1 / W2) | inner 51 x 35.65 x 111 | cannot be decided (W1 / W2 empty) |

  - **V3.0 in the repo (027 amendment A8, `product-dev`, 2026-12-05; orchestrator-verified, *local inspection*, not in raw; uncommitted):** `enclosure/v3.0/` holds **byte-identical copies** of both raw case files (orchestrator `cmp` OK; SHA-256 3MF `537a61183857294e207f66ba33bf9c81da0af53d5f7bf7fe5b0eb59cf2e78fe5`, F3D `68bec66222a45abb338d92304d83d93178a147bd7540c0d2f8bc05cb44882787`; wiki-keeper `sha256sum` re-run: same). Also `enclosure/README.md` (version index, how the user adds a version, agents never touch the CAD files), `enclosure/v3.0/README.md` (hashes, R1–R9 feature table, print settings / material `TBD (user)`, check report; the prototype can reach "fit-tested", not "accepted"), `enclosure/v3.0/checks.txt`, `enclosure/tools/mesh_check.py` (Python stdlib 3MF check: bbox, triangle count, closed mesh, `--probe`) + `test_mesh_check.py` (6 tests OK; orchestrator re-ran; wiki-keeper re-run: 6 OK).
    - The tool's V3.0 mesh results **match** [[sources/case-v3-0-fusion]] (Box 686 / Lid 3504 triangles, both bboxes, both closed; COM hole 15 x 15, top slot 51 x 11, vents, card slot 1.75 mm). No conflict.
    - **Check report V3.0** (`enclosure/v3.0/checks.txt`): **pass** C01–C17 (measured) + C40 (no RST hole) / C41 (never mains inside); **cannot check:** R1 fit (W1 / W2 empty), R2 antenna (W1.15 / W1.9 / W6.12 / W11.8), R7 COM hole vs plug (W1.9 / W10.1), strain-relief sizing (W9 / W10.1), RSSI (W6.8 / P8), material (P1), snap fit (P2); **fail (missing in V3.0, planned next version):** R4 label recess, R5 BOOT pin-hole + text, R6 LED window, R7 A/B terminal at the wall, R7 strain relief, wall fixing.
    - Docs (standing rule D-P9): `docs/cookbook.md` step 4 item 3 -> print `enclosure/v3.0` (prototype) + open-items line; `docs/hardware/BOM.md` enclosure checklist line and 5.1 Case row -> Case V3.0 prototype, new **Carrier plate** row `TBD (027)`.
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
| cookbook (`docs/cookbook.md`) | anyone setting up a new device (start-to-finish; links the other guides) |

Markdown; PDF later, optional (cookbook: no PDF, D-P9). The cookbook row was added 2026-12-05 (D-P9 below). The audience column is the orchestrator's relay of the architect table, condensed *(wording inferred)*.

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
- ~~**PD7** Enclosure = OpenSCAD.~~ **Amended by D-P10 (user, 2026-12-05): Enclosure = the user's Fusion 360 design; agents check the exports.** *(The 2026-12-05 "open" note on V3.0 vs PD7 is resolved; [[sources/case-v3-0-fusion]], E, "Decisions D-P10–D-P13".)*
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

## Decision D-P6 (user, 2026-12-05; user chat relayed by the orchestrator, not in raw)
- **User quote:** "You can proceed and open the gate early as these steps should not be affected by the firmware on site testing. ... please develop these parts to get ready with these as soon as possible." The orchestrator's reply (accepted by the user by proceeding): this is correct **only for the host-side parts**.
- **Opened early (host side, `product-dev`):**
  - **023 Part B:** `production/flash.sh`.
  - **024 Part B:** `production/tools/dmt_mfg.py` + tests, `provision.sh`, `.gitignore`, `devices.csv`, label template, bench test plan, README steps.
- **Still gated on the 021b on-site acceptance + merge + tag `v1.0.0`** (they change the firmware under acceptance): **023 Part A** and **024 Part A** = everything under `firmware/` (board overlay with the bus pins, bin rename, `make_release.sh`, `version.txt`, fctry partition, Kconfig provider switch, test params off). Also still gated: unit 001 provisioning (PD12), all flashing and all on-device checks.
- **Consequences:**
  - 024 Part B derives the **fctry key schema** from the local esp_matter / CHIP sources instead of a Part A report; Part A must confirm it later (`firmware-reviewer` re-check) *(open until Part A)*. Derived schema: see "fctry key schema (024 Part B)" in B.
  - 023 Part B is tested with **synthetic release fixtures**; 023 acceptance step 7 (real `make_release` output) is **deferred** to after Part A.
- **Local inspection 2026-12-05 (orchestrator; re-checked by the wiki-keeper the same day):** `production/` contains only `RELEASE-NOTES.template.md`; no scripts exist yet (an earlier session answer described `provision.sh` / `flash.sh` as planned, not existing). `qrencode` is **not installed** on the host (user action: `sudo apt install qrencode`; tool approved by 024 F1). ~~not installed~~ **Installed later the same day (qrencode 4.1.1; Status 2026-12-05, commit `9600219`).** ESP-IDF v6.0.2 is at `~/esp/esp-idf-v6.0.2` with `nvs_partition_gen.py` present.
- **Spec amendments:** the architect is adding "Amendment 2026-12-05: early gate for Part B (user)" to `tasks/023` and `tasks/024` ~~(in progress; not yet present in either file at the wiki-keeper's check, *local inspection* 2026-12-05)~~; **present in both files** (~~uncommitted~~ committed and pushed in `9600219`) at the wiki-keeper's later check (*local inspection* 2026-12-05).

## Decisions D-P7 / D-P8 (user, 2026-12-05, AskUserQuestion; relayed by the orchestrator, not in raw)
- **D-P7 `flash.sh` asks for no AB-OFF confirmation.**
  - Question asked: should `flash.sh` require the AB-OFF confirmation to be typed at a real terminal? **User answer (verbatim):** "I want the flashing to be as simple as possible. A/B disconnected can be threated as default. Don't need to be checked at flashing".
  - Decision: `flash.sh` does **not** prompt for or check any AB-OFF confirmation. The hard rule **"flash only with A/B disconnected" is unchanged** (it stays in the `RESUME.md` hard rules and the docs); it is the operator's **default precondition**, not checked by the script.
  - `flash.sh` prints a **one-line reminder only**, no prompt (orchestrator's choice).
  - **Residual risk accepted by the user:** flashing with A/B still wired could leave the MAX485-M driver enabled in download mode on the live bus (cf. OS2 boot-window driver-enable risk, [[concepts/firmware-architecture]]) *(inferred)*.
  - Supersedes plan A's "refuses to run until the user types an `AB-OFF` confirmation" (struck in A above) and the `AB-OFF` gate wording in spec 023 (Part B text and acceptance lines, *local inspection* 2026-12-05). Spec change: `tasks/023` "Amendment 2026-12-05 (2)" by the architect (~~**in progress**~~ **written**, ~~uncommitted~~ committed in `9600219`; Status 2026-12-05 below), which also moves writing `SHA256SUMS` to the **last** step of Part A A4 (review finding). Implemented in `flash.sh` (023 Part B done, Status below).
- **D-P8 Label firmware field = release number only (`X.Y.Z`)** (user decision 2026-12-05, relayed by the orchestrator, not in raw). Applies to the 024 label template (Part B). No git hash or board id on the label field *(inferred from "release number only")*.

## Decision D-P9 cookbook + standing docs rule (user, 2026-12-05, AskUserQuestion + chat; relayed by the orchestrator, not in raw)
- **User request (verbatim):** "I want to have a really straightforward how-to/cook book pdf document what describes the project and has the following guidelines: - How to get the latest firmware. - How to flash it. - How to comission the new device. - How to generate the QR code. And whatever information is needed to get a new device to work from scratch".
- **Content = final flow.** User (verbatim): "Use the final flow and from now on it is mandatory to keep the guide up to date. State this in the .md files for yourself. Keep the guides always clean and minimalistic, user friendly and up to date!"
- **Format = GitHub-rendered markdown, no PDF.** User (verbatim): "Alternatively use the .md files but create .md files to github with the same objectives. And keep them simple."
- **Spec:** `tasks/025` "Amendment 2026-12-05: cookbook" (architect). Approved by the user as relayed: plan as drafted; steps not possible yet carry the tag `(pending vX.Y.Z)`; root `README.md` added to `product-dev`'s paths; fix now the `docs/flashing.md` / `docs/commissioning.md` statements that the committed 023 B / 024 B files answer; final flow only. File: `docs/cookbook.md`, ~~to be written~~ written 2026-12-05 by `product-dev` (F docs table above; details below).
  - *Local inspection 2026-12-05 (wiki-keeper):* the amendment in `tasks/025-product-docs.md` is headed "cookbook (approved by the user 2026-12-05)" (it read "DRAFT, awaiting user approval" minutes earlier; updated concurrently); ~~uncommitted~~ committed and pushed in `c4b9003`.
  - ~~*Local inspection 2026-12-05:* `docs/cookbook.md` does not exist yet.~~ **Written 2026-12-05** by `product-dev` (~~uncommitted~~ committed and pushed in `c4b9003`; orchestrator-verified, *local inspection*, not in raw):
    - `docs/cookbook.md`, 92 lines, sections 0–13 + open items. Safety lines 1–7 = the bold headlines of `docs/installer-guide.md` §1 rules 1–6 and 11, word for word (orchestrator checked). Line 8 (orchestrator fix of an ambiguous wording): "`flash.sh` does not check that A/B is disconnected; disconnecting A/B before flashing is your job (D-P7)."
    - Commands match the `flash.sh` usage and the provision CLI (orchestrator checked). Pending tags: `(pending v1.0.1)` on steps 3 and 11; `(pending v1.1.0)` on steps 5, 6, 7. TBDs: `TBD (hw-power)` power; `TBD (027)` case + label size; `TBD (023 A)` console command. All relative links / anchors resolve (product-dev script check).
    - "Short path: [cookbook](cookbook.md)" line added to `docs/user-guide.md`, `installer-guide.md`, `commissioning.md`, `flashing.md`. Q3 fixes: `flashing.md` (flash.sh exists; board id `yd-esp32-s3-n16r8`; `--first` needs `--fctry` on fctry releases, exact size; discriminator line); `commissioning.md` (console line `dmt-matter fabrics=<n> discriminator=<d>`; `TBD (024 F5)` removed). Root `README.md`: status lines + "Start here: docs/cookbook.md"; its `.claude/agents` row fixed.
    - `tasks/025` cookbook amendment: approved and final.
    - *Wiki-keeper local inspection 2026-12-05:* `docs/cookbook.md` = 92 lines; one cookbook link each in the four guides and `README.md`; five `pending` tags at lines 34 / 46 / 54 / 61 / 78; `commissioning.md` line 28 has the `dmt-matter fabrics=` line, no `024 F5`.
- **Standing rule (user, mandatory, all tracks):** every change to firmware behaviour, production scripts, hardware, wiring, enclosure or the process updates `docs/cookbook.md` and the guides it links **in the same step and commit**; guides stay clean, minimal, user friendly and current.
  - Recorded in: `RESUME.md` (one line near the top, all tracks); root `CLAUDE.md` section "User docs must stay current (mandatory, user 2026-12-05)" (*local inspection* 2026-12-05: present, ~~uncommitted~~ committed and pushed in `c4b9003`); `.claude/agents/product-dev.md` (~~not yet checked~~ **applied** 2026-12-05, ~~uncommitted~~ committed and pushed in `c4b9003`: rule bullet added, root `README.md` added to its paths; *local inspection*: line 21 is the docs-current bullet).
  - **Supersedes** `product-dev.md`'s old rule "flashing scripts must refuse until A/B confirmed" (already overtaken by D-P7 above). **Applied:** replaced per D-P7 (no A/B confirmation, one-line reminder); the clause "never erase unless explicitly asked (`--first`)" is **kept**, not superseded (*local inspection*: `product-dev.md` line 19).

## Decisions D-P10–D-P13 case (user, 2026-12-05, AskUserQuestion; relayed by the orchestrator, not in raw)
- **Spec:** `tasks/027-enclosure.md` "Amendment 2026-12-05: user's Fusion case V3.0" (architect; approved by the user 2026-12-05 as relayed). ~~*Local inspection 2026-12-05 (wiki-keeper):* the amendment header in the working tree still reads "(DRAFT, awaiting user approval)"; the architect is finalizing it (orchestrator).~~ **Header final** (orchestrator-verified 2026-12-05; wiki-keeper *local inspection*: `tasks/027` line 138 "(approved by the user 2026-12-05)", with A8 "May start now" and an "Answers" subsection). File uncommitted (`git status`: `M tasks/027-enclosure.md`).
- **D-P10 Case tooling: Fusion 360 replaces OpenSCAD (PD7 amended).** The user designs and iterates the case in Fusion; the repo stores the user's exports; agents only check them against 027 + the measurement worksheet and keep the docs current. The OpenSCAD deliverables (`.scad`, params files, `stl/`) are **dropped** (027 amendment A1 option a).
- **D-P11 Case files:** releases in `enclosure/v<X.Y>/` with the user's original file names: **3MF required**, **F3D** (editable original), **STEP optional**, plus a `README.md` per version. `Knowledgebase/raw/` keeps the V3.0 originals ([[sources/case-v3-0-fusion]]); later versions go **straight into `enclosure/`** (raw only if the user wants a wiki capture). (027 amendment A2.) ~~*Local inspection 2026-12-05:* `enclosure/` does not exist yet.~~ Now exists: `enclosure/v3.0/` (E, "V3.0 in the repo").
- **D-P12 Lid: keep the V3.0 snap fit** instead of the two screws recommended by 027 E3; screws only if the fit test shows the lid comes loose.
- **D-P13 Carrier plate:** the **user** designs it in Fusion as part of the next case version; it needs the W1 / W2 measurements (YD board, MAX485-M).
- **Gate unchanged:** 027 "done" (= one case version accepted) stays gated on the filled worksheet (D-P5). **V3.0 = fit-test prototype.**
- ~~**May start now (no gate; `product-dev`):**~~ **Done 2026-12-05 (027 A8, `product-dev`; orchestrator-verified; uncommitted; details in E "V3.0 in the repo"):** copy V3.0 into `enclosure/v3.0/` (byte-identical, SHA-256 in the README); check script `enclosure/tools/mesh_check.py` (+ test); docs updates under the standing rule (D-P9): cookbook step 4 (case), BOM case row + a new carrier-plate row (027 amendment A4 / A5 / A6).
- **Architect inferences from the mesh (027 amendment A3; *inferred*, not facts, not checked on a board):**
  - The antenna end is **probably at the case floor**: the USB-C COM hole is at the upper corner and the USB-C port is at the board end opposite the antenna (W1.1 wording) -> keep wall screws / metal away from the bottom.
  - If the Lid back wall faces the wall, the vents and the USB-C hole point into the wall; the Box front plate may be the better wall side.
  - The A/B terminal should be fixed in the **Box** so the lid lifts off without pulling it (R9) (assumes the lid slides over the Box).
  - The 024 label template label is **25 x 25 mm** (`production/labels/label-template.svg`; *local inspection*), i.e. the R4 recess size input.
- Still open (user): antenna orientation (to confirm on the board), wall fixing and wall face, print material ([[sources/case-v3-0-fusion]] Open questions).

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
- **Spec gates as approved 2026-11-30:** 023 / 024 wait for the 021b on-site acceptance + merge; 025 and 026-partial may start now; 026-final / 027 wait for the user's measurements + the hw-power decision. (For 027 interpreted by D-P5 2026-12-01: location + filled worksheet, supply option not a gate; see below.) **Amended by D-P6 (user, 2026-12-05):** the 023 / 024 gate now applies to **Part A** (`firmware/`) only; 023 Part B and 024 Part B (host-side `production/` tools) are open.
- P1 starts only after **021b on-site acceptance + merge** of `wip/021b-fixes` (PD10; [[concepts/firmware-architecture]] s7 / s8). **D-P6 (2026-12-05):** still true for 023 Part A (+ tag `v1.0.0`); 023 Part B (`flash.sh`) opened early. 023 Part B **done** 2026-12-05 (~~uncommitted~~ committed and pushed in `9600219`; Status).
- P2 starts only after P1. **D-P6 (2026-12-05):** still true for 024 Part A; 024 Part B (host tools) opened early, independent of P1, with the fctry key schema from local esp_matter / CHIP sources (to be confirmed by Part A). 024 Part B **done** 2026-12-05 (~~uncommitted~~ committed and pushed in `9600219`; Status).
- Unit 001 provisioning only after 021b acceptance (PD12). Unchanged by D-P6; flashing and on-device checks also stay gated.
- P3 final only after P2; P4 final only after user measurements + hw-power decision + MAX3485 choice; P5 only after P4 + hw-power location. (Plan wording; the approved spec gates above name only the user's measurements + the hw-power decision for 026-final / 027, consistent with the MAX3485 now being an option, D23 amended 2026-11-30 *(inferred)*.)
- Any pin-overlay change = bus-touching -> `firmware-reviewer`.
- **027 gate after D-P1 (2026-12-01, recorded fact):** the hw-power **location** part is decided (user chose placement option 4: at the panel, surface case beside / below it; [[concepts/node-power-supply]] Decisions), so the "hw-power location decided" condition of the P5 gate is met. Still open for 026-final / 027: the user's filled worksheet **including the required W6.12 and W11.1, W11.4–W11.9 rows**, and the hw-power **supply option** (A–E, open in the hw-power track). ~~Whether 027 needs the supply choice or only the location is not stated in the gate wording above (plan: "P5 only after P4 + hw-power location"; spec gate: "measurements + the hw-power decision") *(open)*.~~ **Resolved by D-P5 (user, 2026-12-01, AskUserQuestion, not in raw):** 027 waits for the location (met, D-P1) + the filled worksheet only; the supply option is **not** a gate for 027; the power-cable entry is a 027 parameter, default USB-C "COM", until the supply option is chosen. D-P5 covers 027 only; the 026-final gate wording above is not changed by it.
- All flashing per the hard rules in `RESUME.md` (A/B disconnected, mains off for (dis)connecting). **D-P7 (2026-12-05):** `flash.sh` does not check this (one-line reminder only); the rule is the operator's default precondition.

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
- **Accepted residual risk (D-P7, user 2026-12-05):** `flash.sh` does not check A/B; flashing with A/B wired could leave the MAX485-M driver enabled in download mode on the live bus *(inferred)*.
- Unit 001 loses its SmartThings entry with the full bench plan (024 F2) and must be re-paired.
- **Open for Part A (023 A / 024 A), recorded 2026-12-05 (session facts, not in raw):**
  - `SHA256SUMS` is written last by `make_release`; if `RELEASE-NOTES.md` is edited after `make_release`, `SHA256SUMS` must be regenerated (architect note; **decision pending**, at Part A time).
  - 024 A0.2c must confirm the derived fctry schema (B), set `CONFIG_CHIP_FACTORY_NAMESPACE_PARTITION_LABEL="fctry"`, `ENABLE_ESP32_FACTORY_DATA_PROVIDER`, `FACTORY_COMMISSIONABLE_DATA_PROVIDER`, and report what `PrintOnboardingCodes` prints without a passcode on the node.
  - Spec 024 Goal wording "passcode and discriminator" in fctry -> fctry holds the verifier (passcode never stored on the node); wording fix for the architect (B).
  - Label: quiet zone above the QR is 1.2 mm; to fix when the 027 label size is known. Real `qrencode` output to check at 024 T0.2.
  - ~~**Label SVG duplicate ids (follow-up nit for `product-dev`, found 2026-12-05; orchestrator scratch provisioning, *local inspection*, not in raw):** `label.svg` contains the SVG ids `Pattern` and `QRcode` twice, because the `qrencode` SVG is embedded twice (label + card). Both copies are identical, so it likely renders fine *(inferred)*, but duplicate ids make the SVG invalid. Fix: prefix the ids per embed in `embed_svg` (`dmt_mfg.py`).~~ **Fixed 2026-12-05, ~~uncommitted~~ committed and pushed as `07e9b51`** (Status, last bullet). Not yet scanned with a phone; the real scan test is 024 T1.6.
  - Unapplied optional reviewer nits N3 (`flash_args` vs fctry overlap check) and N4 (banner); `shellcheck` not run.
- **Case V3.0 open questions (2026-12-05, [[sources/case-v3-0-fusion]]):** ~~PD7 (OpenSCAD) vs the Fusion 360 design / 027 amendment (architect + user)~~ (answered: D-P10); carrier plate ~~design~~ (designer answered: user, D-P13) + material; antenna orientation in the slot (architect inference: antenna end at the floor, D-P10–D-P13 section); wall fixing and which face goes to the wall; print material; ~~snap vs screws (E3)~~ (answered: snap, D-P12); fit vs the W1 / W2 measurements; parameters (the user could export the Fusion user parameters or a STEP; the F3D is not readable with the installed tools). Gaps vs 027: R4, R5 (pin-hole + text), R6, R7 (A/B terminal, strain relief), wall mount — planned for the next version (user 2026-12-05).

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
- 2026-12-05 (D-P6): the user opened the gates of **023 Part B and 024 Part B** early (host-side `production/` tools, `product-dev`); 023 Part A / 024 Part A (`firmware/`), unit 001 provisioning, flashing and on-device checks stay gated on 021b acceptance + merge + tag `v1.0.0`. Architect amending tasks/023 and tasks/024 (in progress). `production/` holds only the release-notes template; `qrencode` not installed (user action). Nothing flashed.
- 2026-12-05 (later; session facts, orchestrator-verified reports, not in raw; nothing flashed):
  - **023 Part B written** by `product-dev`: `production/flash.sh`, `production/README.md`, `production/releases/.gitkeep` (~~**uncommitted**~~ committed and pushed in `9600219`).
  - `build-verifier`: **PASS** on all runnable checks with two synthetic fixtures; `shellcheck` not installed (**not run**).
  - `firmware-reviewer`: **approve after should-fixes, no blocker.** Should-fixes applied: `SHA256SUMS` covers `manifest.json`, `flash_args` and all files; path rules; manifest validation incl. `guard_mode` and the SIM-name rule; IDF v6.0.2 + esptool check; option value checks; recovery hint; `--update --fctry` warning.
  - ~~Removal of the AB-OFF prompt per **D-P7**: in progress (`product-dev`). Spec 023 "Amendment 2026-12-05 (2)" (D-P7 + `SHA256SUMS` written last in A4): in progress (architect).~~ Both done, see the next bullet.
  - ~~**024 Part B** in progress (`product-dev`).~~ Done, see the next bullet. Label firmware field = `X.Y.Z` (**D-P8**).
  - D-P6 spec amendments now present in tasks/023 and tasks/024 (~~uncommitted~~ committed in `9600219`, *local inspection*).
- 2026-12-05 (023 Part B + 024 Part B done; session facts relayed by the orchestrator and verified by its own re-runs 2026-12-05, not in raw; ~~**all uncommitted**, the user has not given a commit go~~ **committed and pushed in `9600219`**, next bullet; nothing flashed):
  - **023 Part B done:** `production/flash.sh`, `production/README.md`, `production/releases/.gitkeep`; `docs/flashing.md` section 4 step 1 updated for D-P7. Spec 023 has "Amendment 2026-12-05" (early gate, D-P6) and "Amendment 2026-12-05 (2)" (D-P7: no AB-OFF prompt; `SHA256SUMS` written **last** in Part A A4, covering `manifest.json` + each `flash_args`; manifest contract pinned: `variants.w|ro`, `guard_mode` `bus-write` / `bus`, offsets / sizes int or `"0x..."`). Spec 024: AB-OFF wording struck with a pointer (*local inspection* by the wiki-keeper: `tasks/024` line 252).
  - **`flash.sh` behaviour:** one reminder line first ("flash only with A/B disconnected"), no prompt (D-P7); `--first` prints a loud erase warning; `--update` never erases; refuses unless the IDF v6.0.2 environment + esptool are present (warning only in `--dry-run`); `SHA256SUMS` must be non-empty and list `manifest.json`, `flash_args` and every flashed file, with no absolute or `..` entries; `flash_args` paths confined to the variant folder (realpath), option lines limited to `--flash-mode` / `--flash-freq` / `--flash-size` pairs; SIM-name rule (OS5) on the name and the realpath; manifest checks (version, board, `variants.<v>`, `guard_mode` per variant, fctry no overlap); `--fctry` file size must equal the fctry partition size (0x6000) and is accepted only if the manifest has fctry; `--first` without `--fctry` refused on fctry releases; `--update --fctry` allowed with a warning (024 T1.2).
  - **024 Part B done:** `production/tools/dmt_mfg.py`, `production/tools/test_dmt_mfg.py`, `production/provision.sh`, `production/.gitignore` (`devices/`, `__pycache__/`), `production/devices.csv` (header only), `production/labels/label-template.svg` (25 x 25 mm label + 75 x 50 mm card; card size TBD 027), `production/test-plans/p2-factory-data.md`, README steps 2 / 4. fctry schema: see "fctry key schema (024 Part B)" in B. Label fw field = `X.Y.Z` (D-P8).
  - **`dmt_mfg.py` / `provision.sh` refusals:** duplicate serial; unknown module / board; release without fctry; `--dev` needs serial >= 900; non-dev serial >= 900 refused; non-dev provisioning refused while `qrencode` is missing (dev boards allowed without QR). Rollback on failure (folder removed, csv restored). Secrets only in the git-ignored `devices/<serial>/` (mode 700).
  - **Verification:** unit tests: 23 run, OK, 1 skipped (`qrencode` not installed). `build-verifier`: all checks PASS, incl. an independent re-generation of `fctry.bin` (byte-identical), `nvs_tool` read-back = 4 keys only, an independent SPAKE2+ recompute (equals the CHIP test verifier vector), and a local `chip-tool` parse of a generated QR whose manual code matches `codes.txt`; test vectors QR `MT:Y.K9042C00KA0648G00`, manual code `34970112332`. `firmware-reviewer` final: **approve after should-fixes, no blocker**, both parts. Applied and re-verified by the orchestrator: S1 (`flash_args` option-line bypass; the attack case is refused with valid checksums), S2 (stale AB-OFF in the test plan), nits N1, N2, N5–N9, verifier Q1 / Q2.
  - **Not done:** `shellcheck` (not installed); ~~real `qrencode` SVG output (not installed)~~ (done in a scratch run, next bullet); reviewer nits N3 (`flash_args` vs fctry overlap) and N4 (banner) not applied (optional).
  - User actions: ~~`sudo apt install qrencode` (needed before unit labels);~~ (done, next bullet) optionally `sudo apt install shellcheck`.
  - Next: ~~the user's commit go for these files;~~ (committed, next bullet) then (unchanged) 021b on-site acceptance -> 023 Part A / 024 Part A; worksheet; 027 case decision (PD7 vs Fusion V3.0).
- 2026-12-05 (commit + qrencode; orchestrator-verified facts, *local inspection*, not in raw; nothing flashed):
  - **Committed and pushed:** `9600219` "Add production host tools: flash.sh and fctry provisioning (023/024 B)" on `main`, `main` == `origin/main`. Contents: `production/` (`flash.sh`, `README.md`, `devices.csv`, `provision.sh`, `labels/`, `releases/.gitkeep`, `test-plans/`, `tools/`, `.gitignore`), `docs/flashing.md`, the tasks/023 + tasks/024 amendments, wiki + `RESUME.md`.
  - **`qrencode` installed** by the user (version 4.1.1). Unit tests now: **23 run, OK, 0 skipped**.
  - **Scratch provisioning** (serial 001, synthetic fixture release, scratch copy only; the real `production/devices/` was **not** written) produced `qr.svg` and a well-formed `label.svg`. Finding: duplicate SVG ids `Pattern` / `QRcode` in `label.svg` (follow-up nit, Risks / open items above). Not scanned with a phone yet; the real scan test is 024 T1.6.
  - Still not done: `shellcheck`; reviewer nits N3 / N4 (optional). Gates unchanged: 023 A / 024 A, unit 001 provisioning and flashing wait for 021b acceptance + merge + tag `v1.0.0`.
- 2026-12-05 (label duplicate-id fix; orchestrator-verified facts, *local inspection*, not in raw; ~~**uncommitted** on top of head `ba590ea`~~ **committed and pushed as `07e9b51`** "Prefix embedded QR SVG ids per label embed to avoid duplicate ids", `main` == `origin/main`, orchestrator-verified via git 2026-12-05; nothing flashed):
  - `production/tools/dmt_mfg.py`: new `prefix_ids()`; each embedded `qrencode` SVG in the label gets its own id prefix (`qr1-` label, `qr2-` card) and its local references are rewritten. Wiki-keeper *local inspection*: `prefix_ids` present in `dmt_mfg.py`; `git diff --stat`: `dmt_mfg.py` 25 lines changed, `test_dmt_mfg.py` +41.
  - `production/tools/test_dmt_mfg.py`: 3 new tests (prefix rewrite; unique ids on a filled sample label; unique ids with real `qrencode` output); the new tests fail on the old code. Unit tests: **26 run, OK, 0 skipped**.
  - Scratch provisioning (fixture release, scratch copy only; the real `production/devices/` untouched): `label.svg` well-formed, **0 duplicate ids**. Not phone-scanned yet (024 T1.6).
- 2026-12-05 (D-P9; user decision relayed by the orchestrator, not in raw; nothing flashed): cookbook decided (D-P9 above): `docs/cookbook.md`, final flow, GitHub markdown, no PDF; spec `tasks/025` Amendment 2026-12-05 (~~uncommitted~~ committed in `c4b9003`); standing docs-current rule for all tracks (root `CLAUDE.md` section ~~uncommitted~~ committed in `c4b9003`; `RESUME.md` top line). ~~Next: `product-dev` writes `docs/cookbook.md` (+ root `README.md` link, `flashing.md` / `commissioning.md` fixes, `product-dev.md` rule), then the orchestrator fact-checks it against the committed scripts.~~ (done, next bullet)
- 2026-12-05 (D-P9 done; orchestrator-verified, *local inspection*, not in raw; nothing flashed; ~~**uncommitted**~~ **committed and pushed as `c4b9003`**, next bullet): `docs/cookbook.md` written by `product-dev` (D-P9 above: 92 lines, sections 0–13 + open items, pending tags, TBDs, links checked); cookbook link added to the four guides; Q3 fixes in `flashing.md` / `commissioning.md`; root `README.md` "Start here: docs/cookbook.md"; standing rule applied in root `CLAUDE.md` and `.claude/agents/product-dev.md` (old A/B-refuse rule replaced per D-P7, never-erase-unless-`--first` kept); `tasks/025` cookbook amendment final. ~~Next: the user's commit go;~~ then (unchanged) worksheet, 021b -> 023 A / 024 A, architect proposal on the Fusion case vs PD7.
- 2026-12-05 (D-P9 committed; orchestrator-verified via git, not in raw; nothing flashed): `c4b9003` "Add start-to-finish cookbook and keep user docs current (D-P9)" is on `main` and pushed (`main` == `origin/main`); contains `docs/cookbook.md`, the guide / `README.md` / `flashing.md` / `commissioning.md` changes, the root `CLAUDE.md` + `product-dev.md` rule, the `tasks/025` amendment, wiki and `RESUME.md`. Suggested next: architect proposal on the Fusion case vs PD7; other next items unchanged.
- 2026-12-05 (D-P10–D-P13; user decisions relayed by the orchestrator, not in raw; nothing printed or flashed): case decisions recorded (section above): Fusion 360 replaces OpenSCAD (PD7 amended), releases in `enclosure/v<X.Y>/`, snap-fit lid kept, carrier plate by the user in Fusion. Spec `tasks/027` amendment approved (~~header being finalized by the architect~~ header final; uncommitted). 027 "done" still gated on the filled worksheet (D-P5); V3.0 = fit-test prototype. ~~Next: `product-dev` does the "may start now" work (V3.0 copy to `enclosure/v3.0/`, `enclosure/tools/mesh_check.py` + test, cookbook step 4, BOM case + carrier rows), then an orchestrator check.~~ (done, next bullet)
- 2026-12-05 (027 A8 done; orchestrator-verified, *local inspection*, not in raw; **uncommitted**; nothing printed or flashed): `enclosure/v3.0/` (byte-identical V3.0 copies, SHA-256 checked), `enclosure/README.md`, `enclosure/v3.0/README.md` + `checks.txt` (check report: pass C01–C17 + C40 / C41; cannot check R1 / R2 / R7 COM-vs-plug / strain-relief sizing / RSSI / material / snap fit; fail R4, R5, R6, R7 A/B terminal + strain relief, wall fixing), `enclosure/tools/mesh_check.py` + test (6 OK); cookbook step 4 + BOM case / carrier-plate rows updated (E "V3.0 in the repo"). V3.0 can reach "fit-tested", not "accepted"; 027 "done" still gated on the filled worksheet (D-P5). Next: the user designs the next case version (label recess, BOOT hole, LED window, A/B terminal, strain relief, wall fixing, carrier plate) and fills W1 / W2 etc.; commit go pending.
