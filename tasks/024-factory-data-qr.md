# 024 Production P2: factory data partition, per-device codes, QR label, bench test plan

Spec written 2026-11-30 by the architect. It implements phase P2 of the productization plan:
- PD2: per-device unique codes in `fctry`; test DAC and 0xFFF1 / 0x8000 kept;
- PD3: own generator, IDF-bundled tools only;
- PD4: `fctry` at 0x16000 / 0x6000, no erase, no OTA;
- PD11: paper QR sticker and card;
- PD12: unit 001 after acceptance.

All of these are user decisions of 2026-11-30, recorded in wiki `concepts/productization` B, C and G.

Status: **approved 2026-11-30** (user; decisions F1-F6 answered, see the end). F3 narrows the wiki target settings: commissioning data only in `fctry`, no device-instance-info provider (section A1). Part A waits for the gate below. Part B was opened early on 2026-12-05 (user), see "Amendment 2026-12-05".

**Gate: closed for Part A until 023 (P1) is accepted and committed.** (Part B: opened early 2026-12-05, see the amendment.) Unit 001 is provisioned only after 021b acceptance (PD12), and that is already part of the 023 gate.

| Part | Implementer | Model | Why |
|---|---|---|---|
| A firmware | `firmware-dev` (owns `firmware/`, PD13) | sonnet | Kconfig provider switch in esp_matter/CHIP, partition table, a boot-time log line next to the early DE hold; needs source reading and citing |
| B generator + scripts + label + test plan | **`product-dev`** (owns `production/`, PD13; agent created by the orchestrator 2026-11-30) | sonnet | host Python with crypto (PBKDF2, P-256), base38 and Verhoeff encodings, and NVS CSV schema; correctness rests on test vectors, so not haiku |

Order:
1. Part A runs first. Its report fixes the `fctry` key schema and the provider behaviour.
2. Part B implements against that report. Step B0 can run in parallel with Part A.

Review:
- `build-verifier`: Part A builds and guards; Part B host tests and `nvs_partition_gen.py` runs.
- **One independent `firmware-reviewer`** review of A + B. Part A focus: boot order and early DE hold unchanged. Part B focus: the generator's key schema matches Part A, and the vectors are cited.

**Fact rule:** every project fact comes from the wiki. Unknowns are written `TBD` and reported, never guessed. Matter / CHIP / esp_matter / IDF behaviour is *(external)*. The implementer verifies it in the local sources (`firmware/matter/managed_components/`, `$IDF_PATH`) and cites file:line in the report. **No network lookup of codes:** setup codes are never pasted into web services (privacy rule).

## Amendment 2026-12-05: early gate for Part B (user)
User decision 2026-12-05 (chat, relayed by the orchestrator; not in raw): "You can proceed and open the gate early as these steps should not be affected by the firmware on site testing." No design decision (F1-F6, PD2-PD4, PD11, PD12) changes.

**May start now (Part B, `product-dev`):** B0 report, then the B1 file list, unchanged: `production/tools/dmt_mfg.py`, `production/tools/test_dmt_mfg.py`, `production/provision.sh`, `production/.gitignore`, `production/devices.csv` (header only), `production/labels/label-template.svg`, `production/test-plans/p2-factory-data.md` (written, not executed), and steps 2 and 4 of `production/README.md`. The README edit waits until 023 Part B has created and committed `production/README.md`; everything else can run in parallel with 023 Part B.

**Stays gated:**
- all of Part A (everything under `firmware/`, including the A0 report); gate as above, and 023 Part A itself waits for 021b on-site acceptance, merge and tag `v1.0.0`;
- provisioning of unit 001 (PD12) and any real row in `production/devices.csv` or folder in `production/devices/`;
- any flashing; B5 T0 provisioning, T1-T3.

**Order change for Part B only:** "Part B implements against the Part A report" is replaced. Part B derives the `fctry` schema itself, read only, from the local sources: `firmware/matter/managed_components/` (esp_matter / CHIP ESP32 factory provider, `ESP32Config.h`, the Kconfig rows of A1) and the IDF `nvs_partition_gen.py` CSV format. The B0 report answers the A0.2c items for commissionable data only (F3): namespace, every key the provider reads, type, encoding (verifier and salt raw binary or base64), and whether the passcode is read (A0.2d), each with file:line. `fctry_csv` follows that report. When Part A lands, its A0.2c / A0.2d must confirm the same schema; any difference stops unit 001 until Part B is fixed. `firmware-reviewer` I4 then re-checks the generator against the A0 report.

**Checks now vs deferred:**
- Now: every B3 row, including the `nvs_partition_gen.py` round trip (B0.d reader: `components/nvs_flash/nvs_partition_tool/nvs_tool.py` exists in the local IDF tree, architect glob 2026-12-05; B0.d still confirms it), and the CLI refusals. The optional `chip-tool` cross-check is allowed (host only, never a web service).
- No release with a `fctry` partition exists before Part A (`v1.1.0`). CLI tests use a synthetic release fixture created by the tests in a scratch directory, with the manifest shape pinned by 023 Part B (023 amendment), never under `production/releases/`, never committed.
- CLI tests run in a scratch copy of the `production/` tree, so the real `devices.csv` and `devices/` are never written before the gate. `dmt_mfg.py` therefore resolves its paths relative to its own `production/` tree *(inferred)*. If a root option seems necessary, escalate; do not add it silently.
- Deferred to Part A: confirmation of the schema (above); B5 entries that depend on A0 results (A0.2d `PrintOnboardingCodes`, A0.2e blank `fctry`, A0.2f) stay `TBD` in the plan and are filled when Part A lands.
- Deferred to hardware: B5 T1-T3.

**Unstated in B2, resolved provisionally (TBD until review):**
- "Board unknown": a board is known when it equals the release manifest's `board` and `v<ver>/<id>/` exists (023 A4 layout). `dmt_mfg.py` does not read `firmware/`.
- Label "fw version": the version from `--release` (`X.Y.Z`); whether to add `git_short` is `TBD`.

**Host tools (orchestrator, local inspection 2026-12-05):**
- IDF at `~/esp/esp-idf-v6.0.2`; `nvs_partition_gen.py` at `components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py`.
- `qrencode` is **not installed**. The user installs it (`sudo apt install qrencode`). Until then the `qr.svg` step and its test are skipped with a clear message (test skipped, not failed; the CLI prints that `qr.svg` was not made and the label has no QR); everything else must work. Unit 001 is provisioned only with `qrencode` installed.
- `cryptography`: B0.b still checks; missing means stop.

**Review now:** `build-verifier` (`python -m unittest production/tools/test_dmt_mfg.py` with counts and skips, `nvs_partition_gen.py` runs, CLI runs in the scratch tree), then `firmware-reviewer` on Part B: schema derived from sources with file:line, vectors cited, no secret in a git-tracked file, refusals, never flashes (I4 against the B0 report, I5). The Part A review later adds I1-I3 and I4 against A0.2c.

## Goal
- Each node carries its own passcode and discriminator in a `fctry` NVS partition. The test VID / PID and the test DAC stay.
- The production image reads them from `fctry` instead of the built-in test parameters 20202021 / 3840.
- `production/provision.sh` makes, for one device:
  - `fctry.bin`;
  - the QR payload and the 11-digit manual code;
  - a filled label;
  - one `devices.csv` row.
- A bench test plan proves on unit 001 that:
  - the codes work;
  - the fabric survives the partition-table change without erase;
  - the factory reset (D6, never run) works.

## Wiki pages relied on
- `concepts/productization`: B (current and target settings, gap claim, Q1, new BOOT hazard, unit 001), C steps 2-5, G, Risks.
- `concepts/firmware-architecture`:
  - s5 "Commissioning": test codes `MT:Y.K9042C00KA0648G00` / `34970112332` for 20202021 / 3840, confirmed by the 020 console 2026-11-28; `PrintOnboardingCodes` at `kServerReady` only with 0 fabrics; BOOT 5 s -> `factory_reset()`, D6 never run; `CONFIG_NONE_DEVICE_INFO_PROVIDER`;
  - s4 (GPIO0 = strapping + BOOT; MAX485-M DE pull-ups);
  - s6 OS2 / OS5;
  - s8 D6.
- `entities/max485`: driver enabled while GPIO6 floats, "unbounded while EN/RST is held, in download mode".
- `entities/yd-esp32-s3-coreboard`: BOOT = GPIO0 to GND, no external pull-up.
- `concepts/dev-environment`: controllers, SmartThings at the site, HA + python-matter-server at home, commissioning gotchas.
- Spec 023: `flash.sh --fctry`, the manifest `partitions` list.

## Part A (firmware-dev)
### A0. Step 0 (report before any edit)
1. **Q1 of the wiki page.** On `main`, `firmware/matter/partitions.csv` today has `phy_init, data, phy, 0x15000, 0x1000` (architect local inspection 2026-11-30, not in the wiki), so phy ends at 0x16000. Re-check this on the merged tree. If anything sits in 0x16000-0x1BFFF, stop.
2. Read the esp_matter 1.6.1 / CHIP ESP32 sources and report, with file:line:
   - (a) confirm the Kconfig names and values listed in A1 (F3 variant), citing file:line. The architect read them on 2026-11-30 in the local tree; the implementer re-checks them on the merged tree;
   - (b) whether this combination builds. The wiki says the Kconfig allows it, "not yet run on a device";
   - (c) the NVS namespace and every key the ESP32 factory provider reads for **commissionable data**, with type (u8/u16/u32/string/binary) and encoding. Is the verifier raw binary or base64 text? Is the salt? Device-instance-info keys are not needed (F3);
   - (c2) with `EXAMPLE_DEVICE_INSTANCE_INFO_PROVIDER` (F3), which source the CHIP `GenericDeviceInstanceInfoProvider` uses for the serial number, vendor / product name and hardware-version string. In particular: does it read a serial-number key from the `chip-factory` namespace (which moves to `fctry` with the partition label) and fall back to `CONFIG_USE_TEST_SERIAL_NUMBER`? Report the values a controller will see. They must be the same as today (no new strings, F3); if anything changes, stop;
   - (c3) list every key in the `chip-factory` namespace that exists in `nvs` today (if the IDF NVS reader allows it, or by source reading of what writes to that namespace). Moving the label to `fctry` must not hide a runtime-written key. If one exists, stop;
   - (d) whether the setup passcode is read from `fctry` at all, and what `PrintOnboardingCodes` does without it;
   - (e) what the provider does when `fctry` is blank or missing keys: boot abort, error log, or not commissionable;
   - (f) whether `esp_restart()` re-samples the GPIO0 strapping pin on esp32s3 (IDF / TRM text in the IDF tree, if present). If it is not stated, write `TBD (bench test T1.5)`.

   This report is the interface to Part B.

### A1. Files allowed to change
- `firmware/matter/partitions.csv`: add `fctry, data, nvs, 0x16000, 0x6000,` and a comment line citing PD4. Other rows unchanged.
- `firmware/matter/sdkconfig.defaults`: the provider switch, **commissioning data only** (F3, user 2026-11-30). This narrows wiki B "Target settings": `FACTORY_DEVICE_INSTANCE_INFO_PROVIDER` is **not** set. The resulting settings:

  | Kconfig | Value | Source *(external, architect local reading 2026-11-30; A0.2a re-checks)* |
  |---|---|---|
  | `CONFIG_ENABLE_ESP32_FACTORY_DATA_PROVIDER` | `y` | CHIP `config/esp32/components/chip/Kconfig:876` |
  | `CONFIG_FACTORY_COMMISSIONABLE_DATA_PROVIDER` | `y` (choice default once the line above is set; written explicitly) | esp_matter `components/esp_matter/Kconfig:60-75` |
  | `CONFIG_EXAMPLE_DAC_PROVIDER` | `y`, **written explicitly**: with the factory provider on, the choice default flips to `FACTORY_PARTITION_DAC_PROVIDER` | esp_matter `Kconfig:30-40` |
  | `CONFIG_ENABLE_ESP32_DEVICE_INSTANCE_INFO_PROVIDER` | not set (default n) | CHIP Kconfig `:886-894` |
  | `CONFIG_EXAMPLE_DEVICE_INSTANCE_INFO_PROVIDER` | `y` (choice default while the line above is n): CHIP's generic provider, as today | esp_matter `Kconfig:91-101`; `esp_matter_providers.cpp:154-157` |
  | `CONFIG_ENABLE_ESP32_DEVICE_INFO_PROVIDER` | not set (default n) | CHIP Kconfig `:896-903` |
  | `CONFIG_NONE_DEVICE_INFO_PROVIDER` | `y`, unchanged from today (wiki s5) | esp_matter `Kconfig:122-132` |
  | `CONFIG_CHIP_FACTORY_NAMESPACE_PARTITION_LABEL` | `"fctry"` | CHIP Kconfig `:1166-1170` |
  | `CONFIG_ENABLE_TEST_SETUP_PARAMS` | not set (`# CONFIG_ENABLE_TEST_SETUP_PARAMS is not set`) | CHIP Kconfig `:985-992` |
  | `CONFIG_USE_TEST_SERIAL_NUMBER` | unchanged (default `"TEST_SN"`) | CHIP Kconfig `:973-978` |

  - VID / PID 0xFFF1 / 0x8000 unchanged.
  - No vendor, product, hardware-version or serial string is added anywhere (F3). The serial number a controller shows stays whatever it is today; the expected value is the CHIP test default `TEST_SN` *(inferred from the Kconfig help text; `TBD (A0.2c2)`)*. Device-info strings are a later task, once the user picks names.
  - The file applies to W, RO and SIM. All three then need a provisioned `fctry`; dev boards are provisioned like units (F4).
- `firmware/matter/main/app_main.cpp`, `on_matter_event` only. It logs exactly one line at `kServerReady` (F5): `dmt-matter fabrics=<n> discriminator=<d>`.
  - `<d>` comes from the public CHIP commissionable data provider API (`GetSetupDiscriminator`), or is `none` if that fails (plus one error line).
  - `PrintOnboardingCodes` stays only if A0.2d shows it works without a stored passcode; otherwise remove it and its include.
  - Nothing else in `app_main` changes.
- `firmware/matter/version.txt` -> `1.1.0` (023 V1).
- `firmware/README.md`, "Matter image": `fctry`, the new log line, "every board needs `provision.sh` + `flash.sh --fctry`".

**Not allowed:**
- `bus_source.*` and every bus component;
- the order of statements in `app_main` (`bus_source_hold_receive()` stays the first statement, OS5);
- `reset_button.*` (see F6);
- `check_matter_bus.py`, lock files, `managed_components`;
- anything outside `firmware/`.

### A2. Acceptance (Part A)
1. W, RO and SIM build. Guards `bus-write` / `bus` / `sim` pass. Lint passes. 0 own warnings. Size < 75 % of `factory` (report).
2. `build/partition_table/partition-table.bin` decoded with IDF `gen_esp32part.py` shows `fctry` at 0x16000, size 0x6000, and `nvs` / `phy_init` / `factory` unchanged.
3. `build/sdkconfig` of W, RO and SIM: every row of the A1 table holds, in particular `ENABLE_TEST_SETUP_PARAMS` not set, `EXAMPLE_DAC_PROVIDER=y` (not `FACTORY_PARTITION_DAC_PROVIDER`), `EXAMPLE_DEVICE_INSTANCE_INFO_PROVIDER=y`, `NONE_DEVICE_INFO_PROVIDER=y`, VID / PID unchanged. Report the full diff against the 023 release sdkconfig: only provider / partition lines differ.
4. `git diff` of `app_main.cpp`: only `on_matter_event` and possibly one include changed. `bus_source_hold_receive()` is still the first statement of `app_main`.
5. Host tests pass, with counts unchanged (report).
6. The A0 report is complete: Q1, (a)-(f) including (c2) and (c3), with file:line.

## Part B (product-dev)
### B0. Step 0 (report before writing code)
Check in the IDF v6.0.2 Python environment (`. ~/esp/esp-idf-v6.0.2/export.sh`, then `python -c ...`), each with path and version:
- (a) `nvs_partition_gen.py` location in the IDF tree, and its CSV format for u8/u16/u32/string/binary/base64 (cite the IDF file);
- (b) `cryptography` importable, with PBKDF2-HMAC-SHA256 and P-256 point multiplication *(external, expected because esptool depends on it; confirm)*. If it is missing, **stop**;
- (c) `qrencode` on the host (`qrencode --version`), per F1. If it is missing, report it; the user installs the Linux package. No Python QR module is used;
- (d) an IDF NVS reader for the round-trip test (for example `nvs_tool.py` in the nvs_flash component); report the path, or "none".

### B1. Files allowed to change (all new)
- `production/tools/dmt_mfg.py`: pure functions plus a CLI. Stdlib, plus `cryptography` from the IDF environment, plus the IDF `nvs_partition_gen.py` called as a subprocess, plus `qrencode` called as a subprocess for the label image only (F1).
- `production/tools/test_dmt_mfg.py`: `unittest`, run with `python -m unittest` in the IDF environment.
- `production/provision.sh`: a thin wrapper that checks the IDF environment and calls `dmt_mfg.py`.
- `production/.gitignore`: `devices/`.
- `production/devices.csv`: header only.
- `production/labels/label-template.svg`.
- `production/test-plans/p2-factory-data.md`: the bench test plan, section B5.
- `production/README.md`: fill steps 2 and 4 of the process (023 left them `TBD`).

**Not allowed:** `firmware/**`, `production/flash.sh` (unless a defect is found: report it to the orchestrator, do not fix it here), `production/releases/**`, `docs/**`, wiki.

### B2. Generator design (`dmt_mfg.py`)
Pure functions, each unit-tested:
- `valid_passcode(p)`: 1..99999998, and not one of 00000000, 11111111, ..., 99999999, 12345678, 87654321 *(external: Matter Core spec, setup passcode rules; cite the CHIP source check, e.g. `SetupPayload::IsValidSetupPIN`, file:line)*.
- `random_passcode()` / `random_discriminator()`:
  - use `secrets`;
  - the discriminator is 12 bits;
  - the discriminator 3840 and the passcode 20202021 are excluded (the test values, wiki s5), so a provisioned node can never be mistaken for a test-code node.
- `spake2p_verifier(passcode, salt, iterations) -> bytes` *(external: Matter Core spec, SPAKE2+ w0 / L; follow the CHIP reference implementation, cite file:line)*:
  - PBKDF2-HMAC-SHA256 over the passcode as 4-byte little-endian, 80 bytes;
  - w0 = first 40 bytes mod n, w1 = last 40 bytes mod n (P-256 order);
  - verifier = w0 (32 bytes big-endian) || L = w1·G (65 bytes uncompressed): 97 bytes.
- `qr_payload(vid, pid, flow, rendezvous, discriminator, passcode) -> "MT:..."` *(external: Matter Core spec, QR payload bit layout + base38; follow `QRCodeSetupPayloadGenerator`, cite)*. Values are fixed by the wiki: VID 0xFFF1, PID 0x8000, standard flow, rendezvous BLE.
- `manual_code(discriminator, passcode) -> 11 digits` with `verhoeff_check(digits)` *(external: Matter Core spec, manual pairing code; follow `ManualSetupPayloadGenerator`, cite)*.
- `fctry_csv(fields) -> str` in the `nvs_partition_gen.py` format, **commissionable-data keys only**, exactly per the Part A report (A0.2c). No serial, vendor, product or hardware-version key (F3).
- `CLI provision --serial NNN --board <id> --module <max485-m|max3485> --release vX.Y.Z [--dev]`. It refuses when:
  - `production/devices/<serial>/` exists;
  - the serial is already in `devices.csv`;
  - the module or board is unknown;
  - the release folder does not exist, or its manifest has no `fctry` partition.

  It re-draws the discriminator while it collides with `devices.csv`. It writes:
  - `production/devices/<serial>/fctry.csv`, `fctry.bin` (`nvs_partition_gen.py generate ... 0x6000`), `codes.txt` (passcode, discriminator, QR payload, manual code, salt, iterations), the QR image `qr.svg` (rendered locally by `qrencode -t SVG`, F1; never a web generator), `label.svg` (the template filled in);
  - The serial (`NNN`, PD12; dev boards from 900, F4) is a local identifier for the folder, the label and `devices.csv` only. It is **not** written into `fctry` and the node does not report it (F3).
  - one `devices.csv` row with: serial, UTC date, release, board, module, discriminator, `sha256(fctry.bin)`, `flashed=no`.
  - `--dev` marks the row `dev` and requires a serial ≥ 900 (F4).
  - It never writes the passcode, the QR payload or the manual code into `devices.csv`, which is in git.
  - Never flashes. Flashing is `flash.sh --update|--first --fctry production/devices/<serial>/fctry.bin` (023).

### B3. Host tests (mandatory units, known vectors)
| Unit | Vector | Source |
|---|---|---|
| `qr_payload` | passcode 20202021, discriminator 3840, VID 0xFFF1, PID 0x8000, standard flow, BLE -> `MT:Y.K9042C00KA0648G00` | wiki `concepts/firmware-architecture` s5 (020 console 2026-11-28, log M1) |
| `manual_code` | 20202021 / 3840 -> `34970112332` | same |
| `verhoeff_check` | the check digit of `3497011233` is `2` (follows from the row above); plus the classic vector `236` -> `3` | wiki (first); the second is *(external, to be confirmed against the CHIP `Verhoeff` unit test, cite file:line)* |
| `spake2p_verifier` | 20202021, salt `SPAKE2P Key Salt`, 1000 iterations -> the CHIP test verifier | **to be confirmed**: take salt, iterations and expected verifier from the local CHIP sources (test commissionable data / `CHIPDeviceConfig.h` near the test-parameter lines the wiki cites, `:1328` / `:1338`). Cite file:line. If no verifier constant exists in the local tree, report that, and use the CHIP unit-test vector of the SPAKE2+ verifier generator, cited |
| `valid_passcode` | every invalid value from B2 rejected; 1 and 99999998 accepted; 0 and 99999999 rejected | external spec, cited |
| `random_*` | 10,000 draws: all valid, never the test values, discriminator < 4096 | - |
| `fctry_csv` + `nvs_partition_gen.py` | generate a `.bin` of exactly 0x6000 bytes; if B0.d found a reader, read it back and compare every key and value | IDF tool |
| CLI refusals | existing serial, duplicate in CSV, missing release, release without `fctry`: each refused, nothing written | - |

`build-verifier` runs `python -m unittest production/tools/test_dmt_mfg.py` and reports the counts.

Optional cross-check: if `chip-tool` is on the host (D14 allows it), run `chip-tool payload parse-setup-payload <QR>` on one generated code and on the test code. Report the result, or "chip-tool not installed".

### B4. Label (`label-template.svg`, PD11)
- Fields: QR, the manual code in groups of 4-3-4, the serial, the fw version.
- Size: at most the recess (≥ 25 × 25 mm, wiki E); the final size is `TBD (task 027)`.
- The template has placeholders that `dmt_mfg.py` replaces. A second "card" layout (same fields, larger) sits on the same page.
- The label tells the user nothing beyond "Matter setup code; keep the card".

### B5. Bench test plan (`production/test-plans/p2-factory-data.md`)
Every step runs with A/B disconnected and is done per the RESUME hard rules. The plan has:
- IDs T0.n-T3.n;
- for each step: expected output and a pass/fail field;
- a stop rule per stage;
- a header naming the release and unit.

The order follows F2 (recommended variant below).
- **T0 (host):** B3 tests green. Provision unit 001 (`--serial 001 --module max485-m`). Print the label and the card.
- **T1 (bench, home, unit 001):**
  1. T1.1 Before flashing: boot the current image. No onboarding codes printed means fabrics are present (wiki s5); record this.
  2. T1.2 `flash.sh --release v1.1.0 --variant w --update --fctry production/devices/001/fctry.bin` (no erase; writes 0x8000, 0x16000, 0x20000; wiki B).
  3. T1.3 Boot. Expect:
     - the header `fw=1.1.0+<short>`, `dmt-matter source=bus writes=matter`;
     - `dmt-matter fabrics=<n ≥ 1> discriminator=<label value>`: **the fabric survives** (node side), and the discriminator matches the label.
  4. T1.4 With A/B open: OFFLINE, as 021b B2. Stack ≥ 1024 B.
  5. T1.5 **D6 factory reset** (first run on a device):
     - hold BOOT while the node runs, until the reset log line appears, then release;
     - record whether the chip restarts normally while BOOT is still held, or stays in download mode (no app boot lines until RST). This answers A0.2f;
     - expect `fabrics=0` after the reboot, and the discriminator unchanged (`fctry` kept).
  6. T1.6 **Home Assistant:** commission with the **label QR**. Then remove the node, factory reset, and commission with the **manual code**. Both must pass. Read check: the entities appear, LocalTemperature is unknown (OFFLINE, A/B open).
  7. T1.7 Reboot: `fabrics=1`, and HA still controls the node. Re-flash the same release with `--update`: `fabrics=1` again (fabric survives a re-flash).
- **T2 (site, SmartThings):**
  1. Factory reset **with A/B still disconnected**: BOOT only while the node runs (wiki B hazard).
  2. Commission into SmartThings with the label QR.
  3. Then install per 022 S.2-S.4 and run the R checks.
  4. Power-cycle the node: still in SmartThings.
  5. Mark `flashed=yes` for 001 in `devices.csv` (the orchestrator commits it).
- **T3 (record):** results go to the log template of 022 or to a new `production/test-plans/p2-results-001.md`. The orchestrator relays them to `wiki-keeper`.

Stop rules:
- the discriminator differs from the label;
- `fabrics=0` after T1.2;
- T1.5 ends in download mode **and** the node is meant to be reset on site with A/B wired. In that case escalate F6: no site factory reset with A/B wired until it is resolved;
- the QR or manual code is refused by HA (re-check the vectors before anything else).

## Bus-safety rules
- No bus code changes. The early DE hold stays the first statement (OS5). `bus_source_start` stays after node creation (020 boot order).
- The provider switch acts inside `esp_matter::start`, after `source_start` as today. Check this in A0, and report if the provider runs earlier.
- Flashing only through `flash.sh` ~~behind `AB-OFF`~~ (no prompt; A/B disconnected is the operator's default precondition, see 023 "Amendment 2026-12-05 (2)", user D-P7). `provision.sh` never touches a port.
- **New hazard** (wiki B, *inferred*): BOOT held during power-up or RST means download mode, and the MAX485-M driver stays enabled on a wired bus (`entities/max485`). `reset_button.c` fires `factory_reset()` at 5 s **while BOOT is still held** (architect local inspection, `reset_button.c` lines 28-33; confirmed by the orchestrator 2026-11-30 by reading the code: `s_action()` fires inside the poll loop while BOOT is still held). Whether the following restart re-samples GPIO0 is `TBD` (A0.2f, T1.5). Until it is known, every factory reset in the plan and the docs happens with **A/B disconnected**.

## Code-inspection checklist (`firmware-reviewer`)
- I1. 020 I1-I5 still hold:
  - the hold comes first;
  - the order is unchanged;
  - nothing new runs before `bus_source_hold_receive()`;
  - the new log line runs in the Matter task only and touches no bus state.
- I2. The partition table matches PD4 exactly. `nvs` is untouched (fabrics survive `--update`).
- I3. The test setup params are really off in W and RO (`sdkconfig`), so no node answers to 20202021. The DAC provider is still `EXAMPLE_DAC_PROVIDER` and no device-instance-info provider is switched on (F3).
- I4. The `dmt_mfg.py` key names, types and encodings equal the A0.2c report; commissionable-data keys only. The vectors are cited with file:line. No secret goes into a git-tracked file.
- I5. `provision.sh` / `dmt_mfg.py` refuse duplicates and never flash.

## Out of scope
- An own DAC, PAI or CD; chip-cert; esp-matter-mfg-tool; esp_secure_cert (PD2, PD3).
- Flash encryption, secure boot (PD5). OTA or a repartition (PD4).
- A fix to `reset_button.c` (F6).
- Docs (025). Enclosure recess size (027).
- Units other than 001.
- Apple / Google ecosystems.

## Escalate (stop, report)
- A0.1 finds anything in 0x16000-0x1BFFF.
- The provider combination does not build, or needs a `managed_components` edit.
- A0.2c2 shows that a controller-visible string (serial, vendor, product, hardware version) would change, or A0.2c3 finds a runtime-written `chip-factory` key in `nvs`.
- The provider would run before the early DE hold.
- B0.b fails (no `cryptography`).
- A vector cannot be cited from a local source.
- T1.3 shows `fabrics=0` after `--update`.
- T1.5 ends in download mode (see F6).

## Decisions (answered by the user 2026-11-30)
- **F1 (user, 2026-11-30):** `qrencode` (Linux package) approved as a host tool for rendering the label image only. Never a web generator.
- **F2 (user, 2026-11-30):** recommended default. Full bench plan including T1.5-T1.6 at home in HA; the SmartThings entry is re-added on site at T2.
- **F3 (user, 2026-11-30):** commissioning data only for now. No vendor, product or hardware-version strings; device-info strings come later, when the user picks names. Resulting Kconfig: the A1 table (variant with the fewest new strings: `ENABLE_ESP32_DEVICE_INSTANCE_INFO_PROVIDER` off, `EXAMPLE_DEVICE_INSTANCE_INFO_PROVIDER` as today, `NONE_DEVICE_INFO_PROVIDER` as today). New strings: none. **TBD:** the serial number a controller shows stays the CHIP default (expected `TEST_SN`, confirmed in A0.2c2). The local serial `NNN` is on the label and in `devices.csv` only.
- **F4 (user, 2026-11-30):** recommended default. Dev and SIM boards are provisioned like units, serials from 900 upwards, marked `dev` in `devices.csv`.
- **F5 (user, 2026-11-30):** recommended default. Add `dmt-matter fabrics=<n> discriminator=<d>` at `kServerReady`.
- **F6 (user, 2026-11-30):** recommended default. No firmware change now; factory reset only with A/B disconnected; T1.5 measures the behaviour. A download-mode result leads to a separate small task (fire on release after ≥ 5 s).
- **Iteration count and salt (minor):** as written, 1000 iterations and a 32-byte random salt (covered by the user's "all other decisions: recommended default", 2026-11-30).

The option texts below are kept as the record of what was offered.

- **F1. QR image** (needed before Part B). PD3 allows only IDF-bundled tools; a QR encoder is probably not among them (B0.c checks).
  - **Recommended:** the user approves `qrencode` (Debian / Ubuntu package) as a host tool for labels only, like WireViz / OpenSCAD (PD6, PD7). `dmt_mfg.py` calls it for an SVG.
  - Alternatives: (b) an own QR encoder in `dmt_mfg.py` (several hundred lines plus tests); (c) no image, where the user renders the QR from `codes.txt` with an offline tool of their choice.
  - Never a web QR generator: it would send the setup code to a third party.
- **F2. Bench plan on unit 001.**
  - **Recommended:** full plan T1.5-T1.6. D6 and both label codes are tested at home in HA, and the BOOT-reset question is answered with A/B disconnected. Cost: the current SmartThings device entry is lost, and the node is re-added on site at T2 (rename, automations).
  - Alternative: keep the SmartThings fabric and skip T1.5-T1.6. Only T1.3 is tested; D6 and the label codes stay untested until the first real reset.
- **F3. Device instance info in `fctry`.** The wiki target settings include `FACTORY_DEVICE_INSTANCE_INFO_PROVIDER=y`, so `fctry` must also carry the names, serial number, hardware version and so on (keys per A0.2c). The wiki has no product name. **Values the user must give:**
  - vendor name;
  - product name;
  - hardware-version string per board and module (suggestion: `yd-esp32-s3-n16r8+max485-m`);
  - serial format.
  - **Recommended serial format:** 3 digits, `001`, as in PD12.
  - Alternative: keep `NONE_DEVICE_INFO_PROVIDER` (CHIP defaults, as today) and put only commissionable data in `fctry`. This is simpler, but the controller then shows no serial number.
- **F4. Dev and SIM boards** also need `fctry` after this task. **Recommended:** provision them like units, with serials from 900 upwards, marked `dev` in `devices.csv`. Alternative: keep test params in the SIM overlay only. That would be one more config difference between images.
- **F5. Console line** `dmt-matter fabrics=<n> discriminator=<d>` at `kServerReady`. **Recommended:** add it. It is the bench evidence for fabric survival and for the label match, because the node can no longer print the codes. Alternative: none, and rely on the controllers only.
- **F6. BOOT reset timing.** **Recommended:** no firmware change now. The docs rule is "BOOT only while the node runs, factory reset only with A/B disconnected", and T1.5 measures the behaviour. If T1.5 shows download mode after the reset, a separate small task changes `reset_button.c` to fire on **release** after ≥ 5 s.
  - Alternative: make that change now, inside this task. It would be a firmware behaviour change before the evidence.
- **Iteration count and salt (minor):** 1000 iterations, as the CHIP test parameters use, and a 32-byte random salt. The node never computes PBKDF2 (the verifier is stored); only the commissioner does *(external)*.
