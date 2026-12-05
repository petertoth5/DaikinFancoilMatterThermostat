# production/

Audience: the person who builds a release and flashes nodes (the maintainer), with the board on the bench. Plan and decisions: wiki `Knowledgebase/wiki/concepts/productization.md` (A, C, PD1-PD13).

## Hard rules (verbatim from `RESUME.md`, "Hard rules for bench and site"; `RESUME.md` stays authoritative, copied 2026-12-05)
- Never touch "+ A B -" or CP. Connect/disconnect A/B only with the node unpowered and mains off. No flashing, BOOT or held RST with A/B wired; on-site flashing allowed only with A/B disconnected, node unplugged + mains off for (dis)connecting (W4 amended 2026-11-28).
- OS1 site run with the current MAX485-M (MAX3485 = kept 3.3 V option since D23 amended 2026-11-30). OS2 D8 unchanged (single 10k DE pull-down), ~0.3 s boot-window driver-enable risk accepted. OS3 boot latch: `activity` 1–7 -> USB power-cycle, max 2 retries; ≥ 8 or 3rd latch -> abort. OS4 RO direct to GPIO4 + 20k pull-up (amended 2026-11-28: 20k removed on site, user-accepted), module VCC 3.3 V, never 5 V. OS5 never run an image without the early DE hold (the 2a Matter image) with A/B wired; after the site run disconnect A/B first, then re-flash Matter. OS6 control test (checklist E) only after D.10, armed only from E.2, gate E.0.
- **Provisional (2026-11-30, until spec 024 T1.5):** every factory reset (BOOT held 5 s) only with **A/B disconnected**; the reset restarts with GPIO0 still held, possible download mode with the MAX485-M driver enabled (inferred, wiki productization B). Press BOOT only while the node is running.
- STOP rules: checklist B.16/B.W/E (BADFRAME or `gap_bytes` > 0 -> stop, architect; B.W.7 stack < 1024 B -> stop).
- Never mains inside the printed case (wiki `concepts/productization` E).

## Folder map
| Path | Purpose | Task |
|---|---|---|
| `flash.sh` | flash one release onto one node (A/B disconnected; not checked by the script) | 023 |
| `releases/vX.Y.Z/` | released bins, one `flash_args` per variant, `SHA256SUMS`, `manifest.json`, `RELEASE-NOTES.md` (in git, PD8) | 023 (made by `firmware/matter/tools/make_release.sh`) |
| `RELEASE-NOTES.template.md` | release notes template | 025 |
| `provision.sh`, `devices/` (git-ignored secrets), `devices.csv`, `labels/`, `tools/` | per-device factory data, codes, labels | 024 |

## Process (wiki `concepts/productization` C)
1. `make_release`: `firmware/matter/tools/make_release.sh --board <id>` (task 023 Part A; see `firmware/README.md`, "Release").
2. Provision one node (task 024; no port is opened, nothing is flashed):
   - Export the IDF environment, then `production/provision.sh --serial NNN --board <id> --module <max485-m|max3485> --release vX.Y.Z`. Dev and SIM boards: serial 900 or higher and `--dev`.
   - The script refuses an existing serial, a serial already in `devices.csv`, an unknown module or board, and a release without a `fctry` partition. It writes `production/devices/NNN/` (`fctry.bin`, `codes.txt`, `label.svg`, `qr.svg`) and one `devices.csv` row.
   - `devices/` is git-ignored and holds the secrets (passcode, QR, manual code). Never copy them into a committed file. Commit only the new `devices.csv` row.
   - `qr.svg` needs `qrencode` (`sudo apt install qrencode`). Without it the script says so and the label has no QR: do not use that label.
   - Flash with `--fctry production/devices/NNN/fctry.bin` (step 3). The serial NNN is a local id for the folder, label and `devices.csv`; the node does not report it.
3. Flash with A/B off: `flash.sh`, see below.
4. Label: print `production/devices/NNN/label.svg` (label and card on one page; sizes `TBD (task 027)`). Stick the label on the node, hand the card to the user. Step 5 checks the label's discriminator against the console line `dmt-matter fabrics=<n> discriminator=<d>`. Details and bench test: `production/test-plans/p2-factory-data.md`.
5. Bench self-test: boot line, `fw=`, codes match the label, D6 reset, silence with A/B open.
6. Site install per the hard rules above and hw-power (wiki `concepts/node-power-supply`).
7. Commission by QR (SmartThings).
8. User-guide checks.

## Flash a release (step 3)
Prerequisite: the node is unplugged, mains off, **A/B disconnected**. Never flash with A/B wired.

1. Export the IDF environment: `. ~/esp/esp-idf-v6.0.2/export.sh`.
2. Disconnect A/B yourself before you run the script (node unpowered, mains off). The script prints one reminder line and does not ask.
3. Update an already-commissioned node (no erase, pairings kept):
   `production/flash.sh --release v1.0.1 --board yd-esp32-s3-n16r8 --variant w --update --port /dev/ttyACM0`
4. The script refuses unless the IDF v6.0.2 env is active, checks that `SHA256SUMS` lists `manifest.json`, `flash_args` and every flashed file, then runs esptool. Add `--dry-run` first to see the command lines; no port is opened (the IDF check is a warning only in `--dry-run`).
5. `--variant ro` flashes the read-only fallback (`writes=none`), `w` the production image (`writes=matter`).
6. `--first` erases the whole flash: all pairings are lost and a fresh commissioning is needed. Once a release has a `fctry` partition, `--first` needs `--fctry <file>` (the file must be exactly the partition size in `manifest.json`; `provision.sh` makes it so).
7. After flashing, compare the console boot lines and `fw=<version>+<short hash>` with what the script prints.

Version numbers above are examples; the first release folder does not exist yet (gated, task 023 Part A).
