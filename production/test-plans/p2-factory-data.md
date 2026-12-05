# Bench test plan P2: factory data on unit 001 (task 024 B5)

Audience: the maintainer at the bench (home) and on site, with the board in hand. Status: **written, not executed.** Do not start before the gates below are met.

Header (fill in when the run starts):
- Release: `v1.1.0` (TBD: first release with a `fctry` partition, task 024 Part A) / git short: `TBD`
- Unit: `001` (serial, `devices.csv`), board `yd-esp32-s3-n16r8`, module `max485-m`
- Date / operator: `TBD`

## Gates (all must hold)
- 021b on-site acceptance done (PD12), Part A merged and released as above.
- `qrencode` installed: unit 001 is provisioned only with a QR on the label.
- Part A report (A0.2c / A0.2d) confirms the key schema in `production/tools/dmt_mfg.py` (`fctry_csv`). Any difference stops unit 001 until the generator is fixed.

## Hard rules (every step)
Source: `RESUME.md`, "Hard rules for bench and site" (authoritative); wiki `concepts/productization` B.
- Never touch "+ A B -" or CP. Connect or disconnect A/B only with the node unplugged and mains off.
- Every step below runs with **A/B disconnected**. Flash only with A/B disconnected.
- Press BOOT only while the node runs, never while powering up or releasing RST. The factory reset (T1.5) restarts with BOOT possibly still held: possible download mode with the MAX485-M driver enabled *(inferred)*, so never with A/B wired until T1.5 has answered it.
- Never mains inside the printed case.

## Stop rules (stop, do not continue, report to the architect)
- T1.3: the discriminator differs from the label.
- T1.3 or T1.7: `fabrics=0` after an `--update`.
- T1.5 ends in download mode **and** the node is meant to be reset on site with A/B wired: escalate F6; no site factory reset with A/B wired until resolved.
- T1.6: HA refuses the QR or the manual code: re-check the vectors in `production/tools/test_dmt_mfg.py` first.
- Any BADFRAME, `gap_bytes` > 0, stack < 1024 B: 021b stop rules apply.

Pass/fail fields: write `PASS` / `FAIL` and the observed value.

## T0 host (no node connected)
| ID | Step | Expected | Result |
|---|---|---|---|
| T0.1 | `. ~/esp/esp-idf-v6.0.2/export.sh`, then `python -m unittest production/tools/test_dmt_mfg.py` | all tests OK; skips only for `qrencode` if it is missing (then stop: install it) | |
| T0.2 | `production/provision.sh --serial 001 --board yd-esp32-s3-n16r8 --module max485-m --release v1.1.0` | `fctry.bin` 24576 bytes, `qr.svg` made, row in `devices.csv` with `flashed=no` | |
| T0.3 | Optional: `chip-tool payload parse-setup-payload <QR from codes.txt>` | VID 65521, PID 32768, standard flow, BLE, discriminator equals `codes.txt` | |
| T0.4 | Print `devices/001/label.svg` (label and card) | manual code readable in 4-3-4; label fits the recess (size `TBD (task 027)`) | |

## T1 bench, home, unit 001 (HA)
Release folder and tools: `production/flash.sh` (task 023). A/B disconnected, node unplugged before each flash.

| ID | Step | Expected | Result |
|---|---|---|---|
| T1.1 | Before flashing: boot the current image, read the console | no onboarding codes printed means fabrics are present (wiki `concepts/firmware-architecture` s5); record this | |
| T1.2 | `production/flash.sh --release v1.1.0 --board yd-esp32-s3-n16r8 --variant w --update --fctry production/devices/001/fctry.bin --port <dev>`; A/B disconnected beforehand (hard rule; flash.sh prints a reminder, no prompt, D-P7) | no erase; writes 0x8000, 0x16000, 0x20000 | |
| T1.3 | Boot, read the console | header `fw=1.1.0+<short>`; `dmt-matter source=bus writes=matter`; `dmt-matter fabrics=<n >= 1> discriminator=<label value>`: the fabric survives (node side) and the discriminator matches the label | |
| T1.4 | A/B open | OFFLINE as in 021b B2; stack >= 1024 B | |
| T1.5 | **D6 factory reset** (first run on a device): hold BOOT while the node runs until the reset log line appears, release. Record whether the chip restarts normally while BOOT was still held, or stays in download mode (no app boot lines until RST) | `fabrics=0` after the reboot, discriminator unchanged (`fctry` kept). Answers A0.2f: `TBD` | |
| T1.6 | HA: commission with the **label QR**. Remove the node, factory reset (T1.5 way), commission with the **manual code** | both pass; entities appear; LocalTemperature unknown (OFFLINE, A/B open) | |
| T1.7 | Reboot; then re-flash the same release with `--update` | `fabrics=1` both times; HA still controls the node | |

## T2 site, SmartThings
| ID | Step | Expected | Result |
|---|---|---|---|
| T2.1 | Factory reset with A/B **still disconnected**, BOOT only while the node runs | `fabrics=0` | |
| T2.2 | Commission into SmartThings with the label QR | node added | |
| T2.3 | Install per 022 S.2-S.4, run the R checks (022) | R checks pass | |
| T2.4 | Power-cycle the node | still in SmartThings | |
| T2.5 | Set `flashed=yes` for 001 in `production/devices.csv` | the orchestrator commits it | |

## T3 record
Write the results into the 022 log template or a new `production/test-plans/p2-results-001.md`. The orchestrator relays them to `wiki-keeper`.

## Open items filled when Part A lands (TBD)
- A0.2d: what `PrintOnboardingCodes` prints without a stored passcode. Source reading (CHIP `OnboardingCodesUtil.cpp:110-121`, `ESP32FactoryDataProvider.h:53`) says it logs an error and prints no codes once `ENABLE_TEST_SETUP_PARAMS` is off; confirm on the console in T1.1 / T1.3.
- A0.2e: behaviour with a blank `fctry` (boot, error log, or not commissionable). Not tested here; `TBD`.
- A0.2f: whether `esp_restart()` re-samples GPIO0: answered by T1.5.
