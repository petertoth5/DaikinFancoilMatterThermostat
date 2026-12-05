# Flashing guide

Short path: [cookbook](cookbook.md)

**Audience:** the maintainer who flashes a node.
**Status:** DRAFT. `production/flash.sh` and `fctry` are committed (tasks 023 B / 024 B); no release folder exists yet. Values still open are `TBD (023)` or `TBD (024)` until the re-sync pass. The list is at the end.

## 1. Safety first

Read the [installer guide, hard rules](installer-guide.md#1-hard-rules-read-first) before you start.
For flashing these hold:

1. Flash **only with A/B disconnected**. Disconnect them with the node unpowered and mains off.
2. Never press BOOT or hold RST with A/B wired. Press BOOT only while the node runs; never while powering up.
3. Flash from a release, not from a random build. The release name is `TBD (023)`.

Source: `RESUME.md`, "Hard rules for bench and site".

## 2. Environment

1. ESP-IDF v6.0.2, installed at `~/esp/esp-idf-v6.0.2` (wiki `concepts/dev-environment`).
2. Activate it per shell: `. ~/esp/esp-idf-v6.0.2/export.sh`. It is not added to the shell rc on purpose.
3. On WSL2 the board needs `usbipd-win` on Windows. Attach with `usbipd attach --wsl --busid <id>`. The bus id in the wiki was `2-1` for one setup; check yours with `usbipd list` on Windows.
4. Flash through the **COM** USB-C port of the board (the CH343 UART port). It shows up as `/dev/ttyACM0` in WSL. In Windows it is a COM port: `TBD (user, COM number)`.
5. The other port, labelled "USB", is the native USB. Do not use it for flashing. *(mapping inferred from the labels, wiki `entities/yd-esp32-s3-coreboard`)*

Source: wiki `concepts/dev-environment`, "Flashing from WSL2".

## 3. Variants

| Variant | Name | What it does | Boot line to expect |
|---|---|---|---|
| W | production image | reads and writes (from Matter) | `dmt-matter source=bus writes=matter` |
| RO | read-only fallback | writes compiled out | `writes=none` (full line `TBD (023 / 021b re-sync)`) |

1. Use **RO** when the control tests do not pass on site, or when the writes must be off. Flashing the RO image is the switch; there is no runtime switch (wiki `concepts/firmware-architecture` section 6, R2 / R3; P13).
2. Details of when to use RO on a given site: `TBD (022 acceptance)`.

Boot-line source: `RESUME.md`, "Next" item 1. Re-checked against the code in the re-sync pass.

## 4. Flash a release (`flash.sh`)

Usage, as printed by `production/flash.sh --help`:

```
production/flash.sh --release vX.Y.Z --board <id> --variant w|ro (--update|--first) [--fctry <file>] --port <dev> [--dry-run]
```

1. Disconnect A/B yourself before you run the script (node unpowered, mains off). The script prints one reminder line and does not ask.
2. It verifies `SHA256SUMS`. A mismatch stops the script.
3. `--update` writes the bootloader, partition table and app. It **never erases**. Pairings stay.
4. `--first` erases the flash, then writes the same files. **All pairings are lost.** Use it only for a new node, or when asked.
5. `--fctry <file>` writes the per-device commissioning data. It is allowed only if the release has a `fctry` partition (from task 024), and the file must be exactly the partition size. If the release has a `fctry` partition, `--first` without `--fctry` is refused.
6. The script prints the boot lines to expect after a real flash.
7. `--dry-run` prints the esptool command and flashes nothing.

Board id for the current board: `yd-esp32-s3-n16r8`. Per-device codes and `devices/`: made by `production/provision.sh` ([production README](../production/README.md), step 2); never commit them.

## 5. Check a release before flashing

1. In the release folder run `sha256sum -c SHA256SUMS`. It must report OK for every file.
2. Open `manifest.json`: version, git hash, board id, IDF and esp_matter versions, per-variant files and partitions. Field names: `TBD (023)`.
3. The version printed at boot (`fw=<version>+<short hash>`, `TBD (023 V2)`) must match the manifest.
4. Release folder path and layout: `TBD (023)`.

## 6. After flashing

1. Power the node with A/B still disconnected. Watch the console (wiki `concepts/dev-environment`: console on `/dev/ttyACM0`).
2. Expect the boot lines from section 3.
3. The line that reports the fabrics and the discriminator: `dmt-matter fabrics=<n> discriminator=<d>`. `<d>` must equal the label (`production/test-plans/p2-factory-data.md` T1.3).
4. Only then follow the [installer guide](installer-guide.md) to wire the node.

## 7. Roll back

1. Flash an older release with `--update`. Pairings stay if the partition table did not change.
2. The phase-1 probe image is the last resort. It needs an erase and a new commissioning, because it overwrites part of the Matter NVS (wiki `concepts/dev-environment`, "erase-flash again before the 020 image"). The exact procedure: `docs/production/install-checklist.md` section F.2 (`TBD (022)`, the file does not exist yet).
3. Never run an image without the early DE hold (for example the phase-2a SIM image) with A/B wired (RESUME, OS5).

## TBDs in this file
- Windows COM port number: `TBD (user)`.
- RO full boot line, release folder layout, `manifest.json` fields, `fw=` format: `TBD (023)`.
- When to use RO on site: `TBD (022 acceptance)`.
- Install checklist file and its section F.2: `TBD (022)`.
