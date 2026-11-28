---
title: Dev environment
type: concept
sources: ["project-brief.md", "ESP32-S3-DEV-N16R8-US_EN_10048120 (1).pdf"]
updated: 2026-11-28
---

# Dev environment

## Rules (from [[sources/project-brief]])
- Framework: **ESP-IDF**, target `esp32s3` ([[entities/esp32-s3-wroom-1]]).
- Every module is consumed through the **IDF component manager** (`idf-component-manager`, PyPI) and must exist in the **ESP component registry** (components.espressif.com). Nothing else (no git submodules, no vendored third-party code, no Arduino libs).

## Installed setup (done 2026-11-02, local; not from raw)
- Host: WSL2 Ubuntu, Python 3.12.3, 12 cores, ~7 GB RAM.
- Previous broken EIM install (`~/.espressif`, EIM caches, PATH blocks in `~/.bashrc`/`~/.profile`) was removed at the user's request; the old `esp-matter` git clone went with it (git clones of esp-matter are not allowed by the registry-only rule).
- **ESP-IDF v6.0.2** cloned (shallow, recursive) to `~/esp/esp-idf-v6.0.2`; toolchain + Python venv installed with `./install.sh esp32s3` into `~/.espressif` (recreated by the installer; `idf-component-manager` 3.1.2 comes with the venv).
- Activate per shell: `. ~/esp/esp-idf-v6.0.2/export.sh` (not added to shell rc on purpose).
- Skeleton project in `firmware/` (`main/idf_component.yml` declares only `idf >=6.0.2`); `idf.py set-target esp32s3 && idf.py build` succeeds. `build/`, `managed_components/`, `sdkconfig*`, `dependencies.lock` are git-ignored.
- No serial device attached; flashing path from WSL2 (usbipd-win vs Windows flashing) deferred until a board is available. *(Superseded 2026-11-25: see "Flashing from WSL2" below.)*

## Flashing from WSL2 (user setup, bench observation 2026-11-25, user + orchestrator; not in raw)
- `usbipd-win` on Windows (not the Linux `usbipd`): `usbipd attach --wsl --busid 2-1`.
- The board's UART port is a CH343 -> `/dev/ttyACM0` in WSL.
- Connector labels (user observation of the physical board 2026-11-28, not in raw): the two USB-C ports are labelled "COM" and "USB"; **COM = CH343 UART port** (used for flashing and the console so far), USB = native ESP32-S3 USB *(mapping inferred from the labels and [[sources/yd-esp32-s3-coreboard-schematic]] p2; see [[entities/yd-esp32-s3-coreboard]])*.
- `erase-flash` before the first Matter flash. Verified by the successful 2026-11-25 flash and run ([[concepts/firmware-architecture]] section 7).
- **`erase-flash` again before the 020 image (orchestrator correction 2026-11-28, local inspection):** the phase-1 image (nvs 0x9000 len 0x6000, phy 0xF000, app at 0x10000) overwrote 0x10000–0x15000 of the Matter NVS (0x9000 len 0xC000, `firmware/matter/partitions.csv`). *(Superseded: the earlier inference (RESUME 2026-11-27) that flashing the phase-1 image keeps the Matter NVS / HA pairing is wrong.)* The 2026-11-25 HA / Google fabrics are unusable; commission fresh into SmartThings; remove the old HA device entry later ([[concepts/firmware-architecture]] section 7).

## Host build facts (task 001, 2026-11-09; session implementation facts from verified build/test output, not in raw)
- The linux host target (host tests) is selected with `idf.py --preview set-target linux` in IDF v6.0.2.
- The linux host target needs `libbsd-dev`: installed by the user (session 2026-11-25); phase-1 host tests run without the stub (139/0/0). The earlier `~/esp-host-stubs` `CPATH`/`LIBRARY_PATH` workaround is no longer needed.
- esp-clang / clang-tidy are not installed.
- The bus-access lint `firmware/tools/check_bus_access.py` (with its self-test) is stdlib-only Python and runs on every build ([[concepts/firmware-architecture]] section 3).
- ELF check `firmware/tools/check_elf_symbols.py` forbids only `mbc_|mbm_|mbs_|mb_link_write` (line 22; local inspection by the orchestrator, session 2026-11-24). *(Superseded 2026-11-28 by task 019: the script has `--mode read|write`; read mode forbids the write-path prefixes, write mode requires `mb_link_write`, `mb_rtu_build_fc06`, `write_guard_step`; local inspection `check_elf_symbols.py:22-27`; [[concepts/firmware-architecture]] section 3.)* "No Wi-Fi / lwip / Matter linked" in the probe image was a manual `build-verifier` acceptance item, not enforced by tooling. The phase-2a Matter project gets its own separate bus-symbol check ([[concepts/firmware-architecture]] section 3).

## Matter controllers (phase 2a; user statement / user decision, session 2026-11-24, user setup 2026-11-25; not in raw)
| Item | Fact |
|---|---|
| User setup | Home Assistant **Core** in a Docker container on a Synology NAS; an Apple TV for testing; the target site currently uses a SmartThings hub (user statement) |
| 2a acceptance | chip-tool (reference) + Home Assistant (Core + separate `python-matter-server`) + Apple Home (cross-check); SmartThings acceptance on site later (phase 2b/3), incl. test-device registration (user decision) *(2026-11-28: registration not required for generic fingerprints, external; row "SmartThings")* |
| HA Core note | HA Core has no add-ons, so the Matter Server runs as a separate `python-matter-server` container (host network; IPv6 needed on the NAS) (external, unverified) |
| Apple Home | Shows "Uncertified accessory" for test VID 0xFFF1 devices (external, unverified) |
| SmartThings | ~~Typically requires registering test devices (VID/PID) in the SmartThings Developer Workspace (external, unverified)~~ **Corrected 2026-11-28 (architect research, external):** registration **not required for generic fingerprints; an uncertified prompt is expected**. No official SmartThings doc covers test-VID devices; the Developer Console asks for VID/PID only for certification submission; third-party guides (Espressif esp-lowcode-matter `device_setup.md`, Tuya interoperability doc, a SmartThings Community thread) describe an "isn't Matter-certified" prompt -> Continue / Add anyway, no registration (external). The stock Edge driver `matter-thermostat` uses generic device-type fingerprints with no 0xFFF1 entry, so no custom driver or VID/PID registration is needed (external, *inferred*). Consistent with the user's experience (row below). Fallbacks *(uncertain)*: SmartThings app developer mode; Google Home Developer Console project with 0xFFF1 / 0x8000, then Link services to SmartThings |
| SmartThings on site (user statement, session 2026-11-28, not in raw) | The **final controller at the fancoil site is a Samsung SmartThings hub** (phone app SmartThings) on the site's Wi-Fi. The user once commissioned a test Matter thermostat firmware on the same board type (ESP32-S3) into this SmartThings hub; as far as the user remembers, no special steps were needed (no Developer Workspace project / developer mode remembered); that device is no longer in SmartThings. *(Inferred:* the hub/app likely accepts Matter SDK test-DAC devices, VID 0xFFF1, at this site.) ~~**Tension, not resolved:** the user's memory vs the row above (Developer Workspace registration typically required, external, unverified). Architect research on SmartThings commissioning steps and thermostat + fan support is pending~~ **Resolved 2026-11-28:** the architect research (row above, external) agrees with the user's memory; thermostat + fan rendering in [[concepts/firmware-architecture]] section 5 "SmartThings rendering", procedure in section 7 "SmartThings commissioning plan and NVS correction". **Commissioned successfully 2026-11-28 (user + console log `docs/phase1-probe/matter-2026-11-28.log`, project file, not yet in raw):** the 020 image (`8a643a6`, after erase-flash) was commissioned into the site SmartThings hub (site Wi-Fi) with the SmartThings app, **no special steps reported** (user; confirms the user's memory and the research row above); shows as one device, values match the panel; fabric kept across a reboot (`matter-2026-11-28-b.log`); details [[concepts/firmware-architecture]] section 7 "020 on site + SmartThings commissioning 2026-11-28" |
| SmartThings commissioning gotchas (architect research 2026-11-28, external) | Hub must support **Matter over Wi-Fi** and be on the **same LAN / subnet** as the node; current SmartThings app; phone **Bluetooth + Location on**, Nearby devices / Location permissions granted; ESP32-S3 is **2.4 GHz only** (pick the 2.4 GHz SSID); **IPv6 + mDNS** on the LAN, AP / client isolation off (also our own HA experience 2026-11-25, row "Router fix"). Test codes, BLE window and factory reset: [[concepts/firmware-architecture]] section 5 "Commissioning" |
| Multi-admin | Matter multi-admin allows several controllers on one device (external, unverified) |
| python-matter-server (user setup 2026-11-25, verified by a successful commissioning) | Synology NAS, Container Manager project: image `ghcr.io/home-assistant-libs/python-matter-server:stable`, `network_mode: host`, `security_opt: apparmor:unconfined`, volume `/volume1/docker/matter-server:/data`, command `--storage-path /data --paa-root-cert-dir /data/credentials --enable-test-net-dcl`. HA Matter integration via `ws://<NAS-IP>:5580/ws`. `/data` holds the fabric: back it up |
| Android commissioning (user setup 2026-11-25) | HA Android app; Google Play Services commissions into Google's fabric first, then shares to `python-matter-server` ([[concepts/firmware-architecture]] section 7) |
| Router fix (user setup 2026-11-25) | First commissioning failed with "can't reach device": the phone had only an fe80 IPv6 address. Fixed on the ASUS RT-AC88U: IPv6 connection type Native (phone then got a global 2001:… address); Roaming assistant off (default disconnects 2.4 GHz clients below −70 dBm; board was at −81 dBm); AP isolation off. Board RSSI later −45 dBm on another AP |
| Build host risk | CHIP build with about 7 GB RAM (orchestrator `free -g`, session 2026-11-24) may need a parallel-job cap ([[concepts/firmware-architecture]] section 8) |

## Registry facts (fetched from components.espressif.com 2026-11-02; external, not in raw)
- `espressif/esp_matter` 1.6.1, supports all targets incl. esp32s3; page recommends ESP-IDF v6.0.2 for Matter projects; install with `idf.py add-dependency "espressif/esp_matter^1.6.1"`.

## Approved components (user decision 2026-11-07; versions from the registry, external)
- `espressif/esp_matter` ^1.6.1: P2.
- **Removed 2026-11-24:** `espressif/esp-modbus`. The user reversed D7/Q9 and chose an own minimal FC03-only RTU master (E2, user decision, session 2026-11-24, not in raw; [[concepts/firmware-architecture]] section 6 "Task 002 spike decisions"). Reason: the task-002 spike found that 2.1.4 merges slave exception and bad reply into one error and drops the exception code (project evidence, `docs/spikes/002-esp-modbus.md` S3, not a raw source); 2.1.4 was the latest registry version (registry page fetched 2026-11-24, external).
  - *History:* `espressif/esp-modbus` **==2.1.4** exact (pin re-confirmed by the user 2026-11-08, v0.3 Q9): serial master via `mbc_master_send_request` from phase 1 on, only in `components/mb_link/`. *(Superseded 2026-11-07 v0.2 use: P1 only its private `mb_crc16`, P3 its serial master.)*
- **Registry-only rule and own code (user-confirmed interpretation, session 2026-11-24, not in raw):** own project components (e.g. `mb_rtu`, `rs485_port`) are compliant: E2 adds no dependency and removes one.
Details, guards and phases: [[concepts/firmware-architecture]].

## Open questions
1. Closed 2026-11-25: flashing/monitoring from WSL2 via usbipd-win (section "Flashing from WSL2").
2. `espressif/esp_matter` and its (large) dependencies are not yet added; architecture v0.3 approved 2026-11-08, added in phase 2 ([[concepts/firmware-architecture]]). **2026-11-24:** added in the separate project `firmware/matter/` (task 2a-A); step 0 checks it builds on IDF v6.0.2 from the registry only (user decision, session 2026-11-24). **2026-11-25:** step 0 passed (task 015: registry-only, offline configure from lock + cache; build `idf.py reconfigure` + `ninja -C build -j2`, about 26 min clean, no OOM; session fact, [[concepts/firmware-architecture]] section 7). *(Superseded 2026-11-24: "esp-modbus is added in task 002"; esp-modbus is not used, E2.)*
3. Closed 2026-11-25: `libbsd-dev` installed by the user (session fact).
4. Closed 2026-11-25: `python-matter-server` container and IPv6 set up by the user (Matter controllers table).
