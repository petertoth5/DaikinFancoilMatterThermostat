# 023 Production P1: release packaging, board profile, bin rename

Status: **approved 2026-11-30** (user; decisions V1-V5 answered, see the end). It implements phase P1 of the productization plan (PD1, PD8, PD10, PD13; user, 2026-11-30, wiki `concepts/productization` A, G). Part A waits for the gate below. Part B was opened early on 2026-12-05 (user), see "Amendment 2026-12-05". No `AB-OFF` prompt and `SHA256SUMS` last: see "Amendment 2026-12-05 (2)".

**Gate: closed for Part A.** (Part B: opened early 2026-12-05, see the amendment.) The gate opens when both of these hold:
- 021b has passed its on-site acceptance (022 section W, as decided in P13);
- `wip/021b-fixes` (`9f5edea`) has been merged into `main` and tagged `v1.0.0` (PD10).

The spec refers to the merged tree: `sdkconfig.defaults.ro`, `build_ro/` and guard mode `bus-write` all come from 021b.

**Implementers (PD13):**
- Part A: `firmware-dev`, which owns everything under `firmware/`.
- Part B: `product-dev`, which owns everything under `production/`.

The `product-dev` agent exists (`.claude/agents/product-dev.md`, created by the orchestrator 2026-11-30). Part B can run in parallel with Part A. Its acceptance step 7 needs Part A's `make_release.sh` output.

**Model: sonnet for both parts.**
- Part A is IDF CMake glue and a safety-relevant pin move. The pins are bus-touching (wiki `concepts/productization` A).
- Part B is a flashing script with refusal rules on the hard-rule path.
- Neither part is mechanical enough for haiku.

**Review:**
- `build-verifier` (Part A builds, guards, failure proofs; Part B dry runs).
- Then **one independent `firmware-reviewer`** review of A + B. The pin move into the overlay is bus-touching (wiki `concepts/productization` A: "Changing a pin overlay counts as bus-touching").

**Fact rule:** every fact comes from the wiki. Anything the wiki does not state is written as `TBD` and reported, never guessed. External tool behaviour (IDF, esptool, CMake) is labelled *(external)*. The implementer checks it in the local IDF v6.0.2 sources or docs and cites the file and line in the report.

## Amendment 2026-12-05: early gate for Part B (user)
User decision 2026-12-05 (chat, relayed by the orchestrator; not in raw): "You can proceed and open the gate early as these steps should not be affected by the firmware on site testing." No design decision (V1-V5, B1) changes.

**May start now (Part B, `product-dev`):** exactly the Part B file list, unchanged: `production/README.md`, `production/flash.sh`, `production/releases/.gitkeep`. No other file, and no committed test file.

**Stays gated** (the gate above: 021b on-site acceptance, merge of `wip/021b-fixes`, tag `v1.0.0`):
- all of Part A (everything under `firmware/`, including `make_release.sh`);
- any real release folder under `production/releases/v*/`;
- any real flash: `flash.sh` runs only with `--dry-run`, no serial port is opened;
- on-device checks D1 and D2.

**Acceptance checks now vs deferred:**
- Now: check 8 complete (~~wrong confirmation,~~ (see "Amendment 2026-12-05 (2)") tampered bin, `--fctry` without a `fctry` partition, `--variant sim`; `shellcheck` on `flash.sh`). Check 7 bullet 4 (`--dry-run` lines for `w --update`, `ro --update`, `w --first`) runs against a synthetic fixture, plus: `--fctry` accepted and bounded by the manifest size on a fixture that lists `fctry` (PD4: 0x16000 / 0x6000), an oversized file refused, and `--first` without `--fctry` refused on that fixture.
- Deferred to Part A: check 7 bullets 1-3 (they need a real `make_release.sh` run); check 7 bullet 4 is re-run on the first real release folder; `shellcheck` on `make_release.sh`; checks 1-6 and 9 (Part A).
- Deferred to hardware: D1, D2.

**Fixture rule:** the synthetic release (dummy bins, `SHA256SUMS`, `manifest.json`, per-variant `flash_args`) is created by the check commands in a scratch directory, never under `production/releases/`, never committed. `--release` resolves under `production/releases/` and the usage has no release-root option, so the dry runs use a scratch copy of the `production/` tree. `flash.sh` therefore must locate `releases/` relative to its own path and must not read files outside its `production/` tree at run time *(inferred from this rule)*. If a release-root option or environment variable seems necessary, escalate; do not add it silently. The commands that build the fixture go into the report so `build-verifier` can repeat them.

**Interface to Part A that A4 leaves open (TBD, resolved provisionally):**
- `manifest.json` nesting and number format. A4 step 6 names the fields but not the nesting. Part B uses the A4 field names exactly and pins the shape in its report: top level `version`, `git_hash`, `git_short`, `tag`, `board`, `idf_version`, `esp_matter_version`, `build_utc`; one object per variant (~~proposed container `variants.w` / `variants.ro`, TBD~~ container `variants.w` / `variants.ro`, pinned, see "Amendment 2026-12-05 (2)") with `files`, `app_size_pct_of_factory`, `guard_mode`, `partitions[]` (`name`, `type`, `subtype`, `offset`, `size`). `flash.sh` accepts `offset` / `size` as an integer or a `"0x..."` string. The orchestrator relays the pinned shape to Part A as its interface; `firmware-reviewer` checks the match when Part A lands.
- `flash_args` format: per A4 step 4 it is the build's own IDF `flash_args` with relative paths and no erase line *(external)*. The fixture mirrors the format of the local `firmware/matter/build/flash_args` (read only; cite it).
- Already fixed by the spec, no TBD: folder layout `v<ver>/<id>/<variant>/`, `SHA256SUMS` at `v<ver>/` with relative paths, expected `fw=` = `version` + `+` + `git_short` (A1, V2).

**Host tools (orchestrator, local inspection 2026-12-05):** IDF at `~/esp/esp-idf-v6.0.2`. The esptool invocation is still confirmed per B1 and cited.

**Review now:** `build-verifier` (fixture dry runs, refusals, `shellcheck`), then `firmware-reviewer` on Part B: `flash.sh` is on the hard-rule path (I4: ~~`AB-OFF` gate before any esptool call on every path including `--dry-run`,~~ no erase path in `--update`, `--fctry` bounded, ~~checksum before the gate's success path,~~ refusals; see "Amendment 2026-12-05 (2)"). When Part A lands, its review covers I1-I3, I5 and re-checks the manifest / `flash_args` interface against `flash.sh`.

## Amendment 2026-12-05 (2): no AB-OFF prompt; SHA256SUMS last (user D-P7, review)
**1. No `AB-OFF` prompt (user decision D-P7).** User, 2026-12-05 (AskUserQuestion answer, verbatim; not in raw): "I want the flashing to be as simple as possible. A/B disconnected can be threated as default. Don't need to be checked at flashing".
- `flash.sh` no longer asks for the typed `AB-OFF` confirmation: no stdin read, no TTY check, on any path.
- The hard rule "flash only with A/B disconnected" is **unchanged** (RESUME.md hard rules; installer and flashing docs keep it). It is now the operator's default precondition and is not checked by the script.
- `flash.sh` prints a one-line reminder of the rule as its first output (no prompt).
- `--first` still prints the capital-letter warning that all pairings are lost (no prompt).
- `--update --fctry` stays allowed (024 T1.2, PD4) and prints a warning that the commissioning data is replaced.
- Superseded: wiki `concepts/productization` A, plan text "refuses to run until the user types AB-OFF" (`wiki-keeper` records D-P7). In this spec: Goal 5, B1 step 1, B1 step 4 "before the gate", Bus-safety rule, check 8 "wrong confirmation", I4 bullets 1 and 4, and the matching text in "Review now" and in the first amendment are struck through.
- **Accepted residual risk (user, D-P7):** if the operator flashes with A/B still wired, the MAX485-M driver may be enabled while the ESP32-S3 is in download mode, on the live bus (OS2) *(inferred)*. The user accepts this; the rule stays in the docs.

**2. `SHA256SUMS` coverage and manifest validation (`firmware-reviewer` 2026-12-05, should-fix 1; implemented in `production/flash.sh`).** Before any esptool call `flash.sh`:
- refuses a missing or empty `SHA256SUMS`;
- requires it to list `manifest.json`, `<board>/<variant>/flash_args` and every file named in that `flash_args`; rejects absolute paths, `..` and paths outside the release folder;
- validates `manifest.json`: `version` == `--release`, `board`, `variants.<variant>` present, `guard_mode` = `bus-write` for `w` and `bus` for `ro`, no `sim` in any `flash_args` file name, `fctry` not overlapping other partitions;
- checks IDF v6.0.2 and a working esptool before a real run (warning only in `--dry-run`).

**Consequence for Part A (A4), binding:**
- Step order: `SHA256SUMS` is written **last**, after `manifest.json` (step 6) and `RELEASE-NOTES.md` (step 7). Step 5 moves to the end; its content rule is unchanged ("every file, relative paths") and it must include `manifest.json` and each variant's `flash_args`.
- Part A contract (pinned by 023 Part B, see `production/flash.sh`): `manifest.json` has the top-level fields of A4 step 6 and the per-variant objects in a `variants` container keyed `w` and `ro`; `guard_mode` strings are `bus-write` (W) and `bus` (RO); partition `offset` / `size` are integers or `"0x..."` strings. This resolves the `variants.w` / `variants.ro` TBD in the first amendment.

**Acceptance and review, replacing the struck items:**
- Check 8 (dry run): `flash.sh ... --dry-run </dev/null` completes without reading stdin and prints the one-line reminder first; `SHA256SUMS` empty, missing `manifest.json` entry, missing `flash_args` entry, missing entry for a file named in `flash_args`, and a `..` path are each refused; a manifest with the wrong `version` or wrong `guard_mode` is refused; `--update --fctry` prints the commissioning-data warning.
- I4 (`firmware-reviewer`): no stdin read and no prompt on any path; the reminder line is the first output; the `SHA256SUMS` coverage and manifest checks run before any esptool call; `--update` has no erase path; `--fctry` is bounded by the manifest size.

## Goal
1. **Board profile:**
   - The bus GPIOs of a Matter BUS image come from a per-board sdkconfig overlay `firmware/matter/boards/<id>/sdkconfig.board`, not from implicit Kconfig defaults.
   - A new board is added as one overlay file plus one hardware page (`hardware/boards/<id>/board.md`, task 026).
   - CMake refuses a BUS build without a board, and refuses pins on the wiki avoid list.
2. **Bin rename:** the image name says what the image is.
   - The SIM and BUS images can no longer share the name `daikin_matter_skeleton.bin`. This fixes 020 reviewer minor (4), the OS5 hazard (wiki `concepts/firmware-architecture` s5 / s6).
3. **Version:**
   - `firmware/matter/version.txt` holds the release version.
   - The image version string (`esp_app_get_description()->version`, printed as `fw=` in the bus header) carries both the version and the git short hash.
4. **Release packaging:** `firmware/matter/tools/make_release.sh` does the following:
   - builds the production image (W) and the read-only fallback (RO) cleanly for one board;
   - writes `production/releases/v<ver>/` with the bins, flash arguments, checksums, `manifest.json` and a `RELEASE-NOTES.md` stub (PD1, PD8).
5. **Flashing:** `production/flash.sh` flashes a release in one command~~, and only after the operator has typed the `AB-OFF` confirmation (wiki `concepts/productization` A)~~ (no prompt; see "Amendment 2026-12-05 (2)").

The firmware behaviour must not change. Pins, guard modes, boot order, timing and log strings stay as they are. Only the `fw=` value changes.

## Wiki pages relied on
- `concepts/productization`: A (folder structure, board variant = overlay + hardware page, pin overlay = bus-touching), C (end-to-end process), G (phases, gates), PD1-PD13.
- `concepts/firmware-architecture`:
  - s4 "GPIO": TX 5 / RX 4 / DE 6, and the avoid list 0/3/45/46, 19/20, 26-32, 33/34, 35-37, 43/44, 48, minor 39-42;
  - s5 Commissioning;
  - s6 OS5, PR1, PR14, 021b R2/R3;
  - s7 (020 reviewer minors, 021b builds).
- `entities/yd-esp32-s3-coreboard`: J1-4/5/6 = GPIO4/5/6, no on-board loads.
- `entities/esp32-s3-wroom-1`.
- `concepts/dev-environment`: IDF v6.0.2, registry-only, WSL2 + usbipd, `/dev/ttyACM0`.
- RESUME.md hard rules (OS1-OS6, W4 as amended).
- Specs 020, 021b (build variants, guard modes, `build_ro/`), 022 (header strings, sections F and P).

## Part A (firmware-dev): files allowed to change
New:
- `firmware/matter/version.txt`: one line, the version (V1).
- `firmware/matter/boards/yd-esp32-s3-n16r8/sdkconfig.board`: contains `CONFIG_DMT_BOARD="yd-esp32-s3-n16r8"`, `CONFIG_DMT_BUS_TX_GPIO=5`, `CONFIG_DMT_BUS_RX_GPIO=4`, `CONFIG_DMT_BUS_DE_GPIO=6`, and a comment citing wiki s4 and `entities/yd-esp32-s3-coreboard`.
- `firmware/matter/boards/README.md`: how to add a board, in at most 15 lines:
  - copy the overlay;
  - set the id and pins;
  - check the pins against the avoid list (CMake enforces it);
  - write `hardware/boards/<id>/board.md`;
  - `firmware-reviewer` pass, because the change is bus-touching.
- `firmware/matter/tools/make_release.sh`.

Edited:
- `firmware/matter/main/Kconfig.projbuild`: add `config DMT_BOARD`, a string, default `""`, with help text "set only by boards/<id>/sdkconfig.board".
- `firmware/matter/CMakeLists.txt`: version, project name, board checks (Design A1-A3).
- `firmware/README.md`, "Matter image" section:
  - all build commands with the board overlay;
  - new bin names;
  - the manual guard command (today it names `build/daikin_matter_skeleton.elf`);
  - a short "Release" subsection.

**Not allowed:**
- `firmware/main/**`, including `firmware/main/Kconfig.projbuild`. Its pin defaults stay 5/4/6 for the phase-1 images.
- `firmware/components/**`, `firmware/tools/**`.
- `firmware/matter/main/*.c|*.cpp|*.h`.
- `partitions.csv`: task 024 changes it.
- `sdkconfig.defaults*`, `check_matter_bus.py`, lock files, `managed_components`.
- Anything outside `firmware/`.

## Part B (product-dev): files allowed to change
New:
- `production/README.md`:
  - purpose and folder map (wiki `concepts/productization` A);
  - the 8-step process (C) as a list with `TBD (task 024)` for steps 2 and 4;
  - the hard rules, verbatim from RESUME.md "Hard rules".
- `production/flash.sh`.
- `production/releases/.gitkeep`.

Nothing else. `production/devices/`, `devices.csv`, `provision.sh`, `labels/` and `tools/` belong to task 024.

## Design
**A1. Version (V2).** In `firmware/matter/CMakeLists.txt`, before `include(project.cmake)`:
- read `version.txt` and strip it;
- run `git describe --always --dirty --abbrev=7` (the result is used as the hash part);
- set `PROJECT_VER` to `<version>+<hash>`, for example `1.0.1+abc1234` or `1.0.1+abc1234-dirty`.

If git fails, use `<version>+nogit`. *(External: IDF takes `PROJECT_VER` set before `project()` in preference to `version.txt` and git; confirm in the local IDF `tools/cmake/project.cmake` and cite the line.)*

The bus header then reads `fw=1.0.1+abc1234`. Check that the `txn_log` parser and its host tests accept `+` and `-` in the `fw=` token. Part A must not change the parser. If the parser rejects these characters, escalate.

**A2. Project / bin name (V5).** Before `project()`, the name is chosen from the build directory name. The existing guards already tie the SIM config to `build_sim` and the RO config to `build_ro`.

| Dir | Name | Bin |
|---|---|---|
| `build_sim` | `dmt-matter-sim` | `dmt-matter-sim.bin` |
| `build_ro` | `dmt-matter-bus-ro` | `dmt-matter-bus-ro.bin` |
| any other | `dmt-matter-bus` | `dmt-matter-bus.bin` |

- If IDF or CMake refuses a hyphen in the project name, use underscores (`dmt_matter_bus`, ...) and report it.
- The existing directory or config guards must stay. They already make a SIM config in a BUS-named directory fail, so a name and a config cannot disagree silently.
- Report in the README: `esp_app_desc` `project_name` changes. Nothing in Matter or NVS uses it *(to confirm by grep in `firmware/`)*.

**A3. Board checks (V3).** After `project()`, for BUS images only (`CONFIG_DMT_SOURCE_BUS`):
1. `CONFIG_DMT_BOARD` empty -> `FATAL_ERROR`. The message names the overlay path pattern and gives one complete example command.
2. `boards/${CONFIG_DMT_BOARD}/sdkconfig.board` does not exist -> `FATAL_ERROR`.
3. TX, RX and DE are not three distinct values -> `FATAL_ERROR`.
4. Any of the three is in the wiki s4 avoid list {0, 3, 19, 20, 26-37, 43, 44, 45, 46, 48} -> `FATAL_ERROR`. Each number gets its wiki reason in a comment.
5. 39-42 (JTAG by default, "minor" in s4) -> `message(WARNING)`.

The SIM image needs no board: it never drives the bus pins.

**A4. `make_release.sh`.** Bash with `set -euo pipefail`, run from `firmware/matter` with the IDF environment exported.

Usage: `tools/make_release.sh --board <id> [--out <dir>]`. The default `--out` is `../../production/releases`; `--out` exists for tests.

It refuses, with a clear message and a non-zero exit, when:
- `IDF_PATH` is unset, or `idf.py --version` does not report v6.0.2;
- `git status --porcelain` is non-empty (dirty or untracked files outside the ignored set);
- `version.txt` is not `X.Y.Z`;
- `<out>/v<ver>/` already exists;
- `boards/<id>/sdkconfig.board` is missing.

Steps:
1. Print and run `rm -rf build build_ro`. The release is always a clean build; the script says so in its usage text.
2. Build W: `idf.py -B build -D SDKCONFIG=build/sdkconfig -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;boards/<id>/sdkconfig.board" build`.
3. Build RO: the same with `build_ro` and `sdkconfig.defaults;sdkconfig.defaults.ro;boards/<id>/sdkconfig.board`. Use the overlay order from 021b; the board file goes last.
   - The guard modes `bus-write` / `bus` run inside the builds. Any failure aborts the release.
4. For each variant (`w`, `ro`), copy to `<out>/v<ver>/<id>/<variant>/`:
   - the bootloader, partition table and app bin;
   - `sdkconfig`;
   - `flash_args`, rewritten from the build's own `flash_args`: offsets **taken from the build, never hard-coded**, paths made relative to the variant folder, and no erase line.
5. Write `<out>/v<ver>/SHA256SUMS` (`sha256sum` over every file, relative paths). **Moved to after step 7** (written last, includes `manifest.json` and each `flash_args`); see "Amendment 2026-12-05 (2)".
6. Write `<out>/v<ver>/manifest.json`. Python stdlib from the IDF environment, validated by `python -m json.tool`. Fields:
   - `version`, `git_hash` (full), `git_short`, `tag` (or null), `board`;
   - `idf_version`;
   - `esp_matter_version`, read from `dependencies.lock`;
   - `build_utc`;
   - per variant: `files` (name, sha256, size), `app_size_pct_of_factory`, `guard_mode`, and `partitions` (name, type, subtype, offset, size), parsed from `partitions.csv`.
   - `flash.sh` (B1) reads the partitions list, so a later `fctry` partition (024) needs no script change.
7. Write `<out>/v<ver>/RELEASE-NOTES.md`:
   - copy `production/RELEASE-NOTES.template.md` if it exists (task 025);
   - otherwise write a stub with version, hash, board, the two variants and a `TBD` changes list.
8. Never flash, never touch a serial port, never commit. The orchestrator commits the release folder as its own commit (PD8).

**B1. `flash.sh`** (product-dev). Bash with `set -euo pipefail`, IDF environment exported, esptool from the IDF environment *(external: `python -m esptool` / `esptool.py` in IDF v6.0.2; confirm which one, cite it)*.

Usage: `production/flash.sh --release vX.Y.Z --board <id> --variant w|ro (--update|--first) [--fctry <file>] --port <dev> [--dry-run]`. Every option without a default is mandatory.

1. **Hard-rule gate (first output):**
   - print the RESUME.md hard rules; (now a one-line reminder, see "Amendment 2026-12-05 (2)")
   - ~~then require the operator to type `AB-OFF` exactly. Anything else exits without action.~~ (no prompt, D-P7, see "Amendment 2026-12-05 (2)")
   - The rules are: A/B disconnected; node unplugged and mains off while (dis)connecting; never "+ A B -" or CP; no flashing, BOOT or held RST with A/B wired.
   - ~~`--dry-run` asks too, so the gate itself is testable.~~ (see "Amendment 2026-12-05 (2)")
2. Verify `SHA256SUMS` of the release (`sha256sum -c`). On a mismatch, exit.
3. `--update`:
   - writes the variant's `flash_args` set (bootloader, partition table, app);
   - **never erases**, so the fabrics in `nvs` survive (wiki `concepts/dev-environment`, 021b: flash without erase keeps the fabric).
4. `--first`:
   - `erase_flash`, then the same set;
   - prints in capitals ~~before the gate~~ (no prompt, see "Amendment 2026-12-05 (2)") that all pairings will be lost and a fresh commissioning is needed.
5. `--fctry <file>`:
   - only if `manifest.json` lists a partition named `fctry` (from 024 on); otherwise refuse;
   - the offset and size come from the manifest; the file must not be larger than the size;
   - written in the same esptool call.
   - From the first release with a `fctry` partition, `--first` without `--fctry` is refused. After an erase the node would have no commissioning data (024).
6. Variant `sim` does not exist in releases. Any variant other than `w` / `ro` is refused.
7. `--dry-run` prints the exact esptool command line and exits 0 without opening the port.
8. After a real flash it prints what to check: the boot lines from 021b B1 / 022 P.3 (`dmt-matter source=bus writes=matter` for W, `writes=none` for RO) and the expected `fw=<version>+<short>` from the manifest.

## Bus-safety rules
- The bus pins of the YD board stay 5/4/6 (wiki s4). The overlay only makes them explicit.
- Boot order, early DE hold (`bus_source_hold_receive` first, OS5), the guards and all timing are untouched. No C/C++ source changes.
- ~~No flashing path skips the `AB-OFF` gate.~~ (A/B disconnected is the operator's default precondition, not checked by the script; see "Amendment 2026-12-05 (2)") `--update` never erases.
- A board overlay is bus-touching: every new overlay needs a `firmware-reviewer` pass (`boards/README.md` says so).

## Acceptance checks
1. **Builds** (via `make_release.sh --board yd-esp32-s3-n16r8 --out <scratch>`):
   - W and RO build;
   - guard `bus-write` (W) and `bus` (RO) pass;
   - lint passes; 0 own warnings;
   - app < 75 % of `factory` (report bytes and %).
2. **SIM build** in `build_sim/`: guard `sim` passes, and the bin is `dmt-matter-sim.bin`. **Phase-1 builds** (`firmware/build`, `build_write`): unchanged, and their ELF modes pass.
3. **Equivalence with the accepted build:**
   - `diff` of `build/sdkconfig` against the `9f5edea` production build's sdkconfig (the orchestrator gives the path, today `~/dmt-021b-fix/firmware/matter/build/sdkconfig`) shows only the new `CONFIG_DMT_BOARD` line;
   - `CONFIG_DMT_BUS_TX/RX/DE_GPIO` = 5/4/6 in both;
   - the `check_matter_bus.py` symbol sets (forbidden and required) found in both ELFs are identical. Report the `nm` filter used.
   - The same check for RO against the `9f5edea` `build_ro`.
4. **Names:**
   - bins as in A2;
   - no `daikin_matter_skeleton` string left in `firmware/` outside `managed_components` and the build directories;
   - the README commands work as written. `build-verifier` runs each one once.
5. **`fw=`:** `strings` on the W app bin shows `<version>+<short>`. The phase-1 and Matter host tests pass, with counts unchanged from the merged tree (report them). Any `txn_log` test that covers the header still passes.
6. **Failure proofs** (scratch or revert; report each):
   - (a) W build without the overlay -> CMake FATAL naming the overlay;
   - (b) overlay with DE = 0 -> FATAL;
   - (c) TX = RX -> FATAL;
   - (d) `CONFIG_DMT_BOARD="nope"` -> FATAL;
   - (e) GPIO 40 -> WARNING only;
   - (f) `make_release.sh` on a dirty tree, with an existing release dir, and with `version.txt` = `1.0` -> each refused, non-zero exit.
7. **Release folder** (scratch `--out`):
   - `sha256sum -c SHA256SUMS` passes;
   - `manifest.json` parses, and its fields match the builds (hash = `git rev-parse HEAD`);
   - the `flash_args` offsets equal the build's own;
   - `flash.sh --dry-run` on this folder prints a correct esptool line for `w --update`, `ro --update` and `w --first`.
8. **`flash.sh` refusals** (dry run):
   - ~~a wrong confirmation text exits;~~ (replaced, see "Amendment 2026-12-05 (2)")
   - a tampered bin (one byte changed in a scratch copy) fails the checksum;
   - `--fctry` on a release without a `fctry` partition is refused;
   - `--variant sim` is refused.
   - If `shellcheck` is on the host, both scripts are clean; if it is not, say so.
9. `git diff` is empty for all "not allowed" files. No `dependencies.lock` change, no new component.

## On-device check (bench, A/B disconnected, per the hard rules; when the board is next on the bench)
- D1. Run `flash.sh --release v<ver> --board yd-esp32-s3-n16r8 --variant w --update`. Expect:
  - boot lines as 021b B1: `dmt-matter source=bus writes=matter`, and the header ends ` writes=matter` with `fw=<version>+<short>`;
  - with A/B open: OFFLINE;
  - the fabric is kept (no erase): the controller still lists the node after it reconnects to Wi-Fi.
- D2. The same for `ro`: `writes=none`. Then flash `w` back.

## Code-inspection checklist (`firmware-reviewer`)
- I1. The overlay pins equal wiki s4 (5/4/6), and the avoid list in CMake equals s4 exactly, with reasons.
- I2. No C/C++ change. Boot order and early DE hold are untouched (020 I1-I5 hold).
- I3. A name and a config cannot disagree, in every variant and directory.
- I4. `flash.sh`:
  - ~~the `AB-OFF` gate comes before any esptool call, on every path including `--dry-run`;~~ (see "Amendment 2026-12-05 (2)")
  - `--update` has no erase path;
  - `--fctry` is bounded by the manifest size;
  - ~~the checksum is checked before the gate's success path.~~ (replaced by the amended I4, see "Amendment 2026-12-05 (2)")
- I5. `make_release.sh`: offsets from the build, refusal rules, no flashing, no commit.

## Test strategy
- No new pure C logic, so no new host unit tests.
- CMake checks: proved by failure proofs 6a-6e.
- Scripts: proved by checks 6f, 7, 8 (dry runs, tamper test).
- Behaviour equivalence with the accepted image: check 3. The real flash is D1/D2.

## Out of scope
- Factory data, `fctry`, QR, labels, `provision.sh` (024).
- Docs beyond `firmware/README.md` and `production/README.md` (025).
- Hardware pages (026).
- A board id printed on the console.
- A second board overlay.
- OTA, flash encryption, secure boot (PD5).
- Changing any log string other than the `fw=` value.

## Escalate (stop, report)
- The `txn_log` parser or a test rejects the new `fw=` format.
- IDF ignores `PROJECT_VER`, or the name cannot follow the directory.
- The sdkconfig equivalence diff shows more than `CONFIG_DMT_BOARD`.
- Any need to touch a "not allowed" file.

## Decisions (answered by the user 2026-11-30)
- **V1 (user, 2026-11-30):** recommended default. Tag `v1.0.0` on the merge commit of the accepted 021b fixes (PD10). `version.txt` = `1.0.1`. The first release folder is `production/releases/v1.0.1/`. P2 (024) becomes `v1.1.0`.
- **V2-V5 (user, 2026-11-30):** recommended defaults as written below. V2: `fw=<version>+<short hash>[-dirty]`. V3: overlay required for BUS builds, CMake refuses without one. V4: one `flash_args` per variant, erase is a `flash.sh` mode. V5: names `dmt-matter-bus`, `dmt-matter-bus-ro`, `dmt-matter-sim`.

The option texts below are kept as the record of what was offered.

- **V1. Version numbering.**
  - **Recommended:** tag `v1.0.0` on the merge commit, as PD10 says (that is exactly the code accepted on site). `version.txt` starts at `1.0.1`. The first release folder is `production/releases/v1.0.1/`: the same behaviour as v1.0.0, plus the tooling from this task (proved by check 3). Task 024 then bumps to `1.1.0`.
  - Alternative: move the `v1.0.0` tag to the P1 commit and package it as `v1.0.0`. The tag would then no longer be the code that was tested on site.
- **V2. Version string.**
  - **Recommended:** `fw=<version>+<short hash>[-dirty]`. The hash stays visible on the console, as all checklists since phase 1 expect.
  - Alternatives: version only (IDF default with `version.txt`); hash only (today).
- **V3. Board selection.**
  - **Recommended:** the overlay is required for BUS builds; CMake refuses without one. Plain `idf.py build` then needs the `-D SDKCONFIG_DEFAULTS=...;boards/<id>/sdkconfig.board` option, and the README gives the line. A new board can never silently inherit the YD pins.
  - Alternative: the YD board as the default in `sdkconfig.defaults`, with overlays only for other boards. This is shorter for dev builds, and a forgotten overlay goes unnoticed.
- **V4. One `flash_args` per variant** instead of `flash_args` + `flash_args.first` (wiki A). **Recommended:** a single file; the erase is a `flash.sh` mode, and the written file set is the same today. Alternative: two files, as the plan text says.
- **V5. Names:** W `dmt-matter-bus`, RO `dmt-matter-bus-ro`, SIM `dmt-matter-sim`. **Recommended** as listed. The plan names only `dmt-matter-bus`; the RO and SIM names are new here.
