# AGENTS.md

Procedure for an AI agent that sets up a new thermostat node with the user.
[docs/cookbook.md](docs/cookbook.md) owns every command; this file links to it and adds only checks, stop points and rules.
Legend: `[A]` the agent runs it. `[U]` the agent hands it to the user and waits for the user's answer.

## New node
Safety rules: [installer guide section 1](docs/installer-guide.md#1-hard-rules-read-first).

**Safety questions (G3).** Continue only on an explicit yes. No answer, "not sure" or a partial yes means stop.
- Q-FLASH, before every flash (including `--first`, `--update`, retries, RO fallback), every BOOT or RST press, every factory reset, and before opening the serial console (it may reset the node): "Are the A and B wires removed from the node, and is the node powered only by USB from this PC?"
- Q-CONNECT, before the user connects A/B (step 9): "Is the node unplugged from USB and is mains off?"

One yes covers one action only. Ask again before each retry, each re-flash and each BOOT or RST press, and after any pause, power-cycle or REFUSED. A BOOT press or factory reset needs the node running on USB only. Never hold BOOT while powering up or resetting the node; never hold RST.

1. `[A]` Detect: `uname -r` (contains `microsoft` means WSL2); repo clone and `git status`; `~/esp/esp-idf-v6.0.2` present; `qrencode` present; `/dev/ttyACM*` present. Report a short table.
2. Tools ([cookbook 2](docs/cookbook.md#2-set-up-your-pc-once)):
   - `[A]` IDF clone and `./install.sh esp32s3` (no sudo; ask before the multi-GB download). Verify: `idf.py --version` (after `export.sh`) reports v6.0.2.
   - `[U]` Anything with `sudo`: print the command, the user runs it. Verify `[A]`: `qrencode --version`.
   - `[U]` WSL2: `usbipd-win` install and `usbipd attach` run on Windows. Verify `[A]`: `ls /dev/ttyACM0`. If `/dev/ttyACM0` is absent, steps 1-5 may continue; steps 6-7 wait until the user has attached the board.
3. `[A]` Get the release ([cookbook 3](docs/cookbook.md#3-get-the-latest-firmware)): `git pull` (if step 1 showed local changes, ask the user first); newest `production/releases/vX.Y.Z/`. `flash.sh` verifies `SHA256SUMS`; optional manual check: `sha256sum -c SHA256SUMS` in the release folder ([flashing](docs/flashing.md)). No release: stop and offer [build from source](docs/build-from-source.md) (maintainer only). `(pending v1.0.1)`
4. `[U]` Build the node ([cookbook 4](docs/cookbook.md#4-build-the-node)): wiring, case, power. Only ask "done, A/B to the panel not connected?".
5. `[A]` Provision ([cookbook 5](docs/cookbook.md#5-make-the-codes-qr-and-label)): ask the user for the serial (propose the next free one: the next 3-digit number after the highest unit serial in `production/devices.csv`, 001 if none; dev boards 900+ only with `--dev`), run `provision.sh`. Verify the 4 files exist and their sizes. Never open `codes.txt`, `fctry.bin` or `qr.svg`. `(pending v1.1.0)`
6. Flash ([cookbook 6](docs/cookbook.md#6-flash-a-new-node-ab-disconnected)):
   - `[A]` `--dry-run` first; show the command.
   - `[U]` Ask Q-FLASH and wait.
   - `[A]` The same command without `--dry-run`. On `REFUSED: <reason>` stop and report the line; never edit a script or pass other options to get around it.
   - Any further flash (retry, `--update`, RO fallback) and any RST or BOOT press: ask Q-FLASH first. Never ask the user to hold RST.

   `(pending v1.1.0)`
7. Bench check ([cookbook 7](docs/cookbook.md#7-bench-check-ab-still-disconnected)): Opening the console may reset the node: ask Q-FLASH first; tell the user not to hold BOOT or RST. `[U]` the user opens the console (command `TBD (023 A)`) and pastes only the `dmt-matter ...` and `fw=` lines, never lines with setup codes. `[A]` Compare them with what `flash.sh` printed and with the release version. `[U]` The user compares the discriminator with the label. `(pending v1.1.0)`
8. `[U]` Label ([cookbook 8](docs/cookbook.md#8-label)): print, stick, hand the card over.
9. `[U]` Install ([installer guide](docs/installer-guide.md)): all physical work, mains and A/B. List the hard rules (link above) and wait. Gates before A/B is connected: step 7 passed on the release image (`fw=` and `writes=` match the release); the image is the release Matter image (early DE hold, never SIM/probe/local build); Q-CONNECT answered yes; only the user connects A/B.
10. `[U]` Commission ([commissioning](docs/commissioning.md)): the user scans the QR on the phone. Walk the [prerequisites](docs/commissioning.md#1-prerequisites) and [if it fails](docs/commissioning.md#7-if-commissioning-fails).
    If commissioning needs a factory reset ([user guide 4](docs/user-guide.md#4-factory-reset)): A/B must be disconnected first; ask Q-FLASH; until 024 T1.5 the reset is untested. After a factory reset, `--update` or RO re-flash, before A/B is reconnected: repeat step 7 and ask Q-CONNECT.
11. `[A]` Finish: show `git status`. Commit only the new row, and only if the user asks: `git add production/devices.csv`, never `-a`. Report what was done.

## Never
1. Run `flash.sh` or any flash or erase, open the console, or tell the user to press BOOT, hold RST or reset the node, without a fresh yes to Q-FLASH.
2. Tell the user to hold BOOT while powering up or resetting the node, or to hold RST.
3. Tell the user to connect A/B to a node not just verified at step 7 as running the release image; never to a node running an unknown, SIM, probe or local image.
4. Use `--first` on an installed node, or on any node whose pairings the user has not agreed to lose.
5. Run or flash a SIM or phase-1 probe image.
6. Flash anything not from `production/releases/vX.Y.Z/`; never a local or worktree build.
7. Work around `REFUSED:` by editing a script, passing other options, or calling esptool or idf.py directly.
8. Flash while the panel or a mains-side supply is connected to the node.
9. Run `sudo`.
10. Touch `Knowledgebase/raw/`.
11. Read, print or send setup codes, QR images or `fctry.bin` to any web service or into chat; never read the contents of `production/devices/`.
12. Commit `production/devices/`.
13. Edit `firmware/`, `production/*.sh` or docs during a node session. Report doc gaps instead.
14. Push without the user asking.
