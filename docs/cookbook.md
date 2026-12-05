# Cookbook: one new device, start to finish

**Audience:** anyone building and deploying a new node.
Short path only. Details are in the linked guides.
**Status:** no release exists yet (first one after the on-site acceptance). Steps 1, 2, 4, 9 and 10 work today; step 12 (factory reset) is untested until 024 T1.5; step 13's RO re-flash needs a release; steps tagged `(pending v1.0.1)` or `(pending v1.1.0)` need that release.

## 0. What this is
1. A Matter-over-Wi-Fi thermostat node for the Daikin EKWHCTRL1 panel.
2. It is the only Modbus master on the panel's "A A B B -" port.
3. Not certified. Hobby / small batch.

## Words used here
- **Matter / controller / commissioning:** Matter is the smart-home standard. The controller (hub or server, e.g. SmartThings) is what you add the node to. Commissioning is that adding.
- **A/B:** the panel's Modbus RS485 pair, one A and one B of the "A A B B -" block.
- **"+ A B -" / CP:** other panel terminals. Never touched.
- **Variant `w` / `ro`:** `w` is the normal Matter image (reads and writes). `ro` is the read-only fallback (writes compiled out).
- **`fctry`:** per-device factory data. It holds the setup code.
- **Discriminator:** a number the node reports on the console. It must equal the one on the label.

## 1. Safety (read first)
1. **Never touch "+ A B -" or CP.**
2. **Connect or disconnect A/B only with the node unpowered and mains off.**
3. **No flashing, no BOOT press and no held RST while A/B are wired.**
4. **Press BOOT only while the node is running. Never hold BOOT while powering up or resetting.**
5. **Factory reset only with A/B disconnected.**
6. **Module VCC comes from the board 3V3 pin. Never 5 V.**
7. **No mains inside the printed case.**
8. `flash.sh` does not check that A/B is disconnected; disconnecting A/B before flashing is your job.

Sources and the other rules: [installer guide section 1](installer-guide.md#1-hard-rules-read-first).

## 2. Set up your PC (once)
1. Linux or WSL2.
2. Clone this repo: `git clone https://github.com/petertoth5/DaikinFancoilMatterThermostat.git` (or with a GitHub SSH key: `git clone git@github.com:petertoth5/DaikinFancoilMatterThermostat.git`)
3. Install ESP-IDF v6.0.2: shallow, recursive clone of the IDF tag v6.0.2 into `~/esp/esp-idf-v6.0.2` *(external, [Espressif get-started](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/get-started/index.html))*, then `./install.sh esp32s3` in that folder.
4. Activate it in each shell: `. ~/esp/esp-idf-v6.0.2/export.sh`
5. `sudo apt install qrencode`
6. Serial port, WSL2: install `usbipd-win` on Windows, find the board with `usbipd list` *(external)*, then `usbipd attach --wsl --busid <id>`. The board's UART port appears as `/dev/ttyACM0`.
7. Serial port, native Linux: usually `/dev/ttyACM0`. Check with `ls /dev/ttyACM*`.

## 2a. What you need
1. Parts: [BOM section 5.1](hardware/BOM.md#51-current-build-yd-board--max485-m-at-33-v).
2. The PC from section 2.
3. A Matter controller: SmartThings, or Home Assistant as the reference controller.

## 3. Get the latest firmware
1. `git pull`
2. The newest folder `production/releases/vX.Y.Z/` is the latest release.
3. Read its `RELEASE-NOTES.md` and the root [CHANGELOG](../CHANGELOG.md).

No release yet, or you develop? [Build from source](build-from-source.md).

(pending v1.0.1)

## 4. Build the node
1. Wire it: [wiring section 2](hardware/wiring.md#2-pin-table-max485-m-current-build), no soldering: [wiring section 4](hardware/wiring.md#4-no-soldering-build-prod-d). Leave A/B to the panel unconnected for now.
2. Power: `TBD (hw-power)`.
3. Case: print `enclosure/v3.0` (prototype; no label recess, BOOT hole, LED window, strain relief or wall fixing yet): [enclosure README](../enclosure/README.md)

## 5. Make the codes, QR and label
1. Run: `production/provision.sh --serial NNN --board yd-esp32-s3-n16r8 --module max485-m --release vX.Y.Z`
2. It writes `production/devices/NNN/`: `fctry.bin`, `codes.txt`, `label.svg`, `qr.svg`. It also adds one row to `production/devices.csv`.
3. `devices/` holds secrets and is git-ignored. Never commit it. Commit only the new `devices.csv` row.

(pending v1.1.0)

## 6. Flash a new node (A/B disconnected)
1. Check the command first:
   `production/flash.sh --release vX.Y.Z --board yd-esp32-s3-n16r8 --variant w --first --fctry production/devices/NNN/fctry.bin --port /dev/ttyACM0 --dry-run`
2. Run the same command without `--dry-run`. `--first` erases the flash.
3. Variants and rollback: [flashing](flashing.md).

(pending v1.1.0)

## 7. Bench check (A/B still disconnected)
1. Open the console on `/dev/ttyACM0`: command `TBD (023 A)`.
2. Expect the boot lines that `flash.sh` prints: `dmt-matter source=bus writes=matter` and `fw=<version>+<short hash>`.
3. Expect `dmt-matter fabrics=<n> discriminator=<d>`. `<d>` must equal the label.

(pending v1.1.0)

## 8. Label
1. Print `production/devices/NNN/label.svg`.
2. The sticker goes on the node. The card goes to the user.
3. Size: `TBD (027)`.

## 9. Install
Follow the [installer guide](installer-guide.md).

## 10. Commission
1. Open the controller app (SmartThings).
2. Add a device (Matter).
3. Scan the label QR, or type the 11-digit manual code from the label.

Controller details, prerequisites and failures: [commissioning](commissioning.md).

## 11. Update an installed node
1. A/B disconnected. Pairings are kept.
2. `production/flash.sh --release vX.Y.Z --board yd-esp32-s3-n16r8 --variant w --update --port /dev/ttyACM0`

(pending v1.0.1)

## 12. Factory reset
A/B disconnected. Steps: [user guide section 4](user-guide.md#4-factory-reset).

## 13. If something is wrong
1. Unplug the node. The panel works alone.
2. A/B disconnected: Flash the RO variant: `--variant ro` ([flashing](flashing.md)).
3. Check the [commissioning prerequisites](commissioning.md#1-prerequisites).
4. `flash.sh` prints `REFUSED: <reason>`. Read that line.

## Open items
- Tagged steps, first release: 3, 11 (v1.0.1).
- Tagged steps, `fctry` / QR: 5, 6, 7 (v1.1.0).
- `TBD (hw-power)`: power. `TBD (027)`: label size, accepted case version. `TBD (023 A)`: console command.
