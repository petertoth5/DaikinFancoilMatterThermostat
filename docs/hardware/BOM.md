# Bill of materials (whole process + final deployment)

As of 2026-11-27 (sections 1, 2, 4 updated for the user decisions of 2026-11-27). Refs: ekw = wiki `entities/ekwhctrl1`, max485 = `entities/max485`, esp = `entities/esp32-s3-wroom-1`, topo = `concepts/bus-topology`, arch sN = `concepts/firmware-architecture` section N, dev = `concepts/dev-environment`, chk X = `docs/phase1-probe/checklist.md` section X, [setup 2026-11-25] = user setup of today's session (not in raw).

> Sections 1-4 are the history of the bench / phase-1 / plan state (as of 2026-11-27), kept unchanged. The current per-unit list is **section 5**. Audience: builder.

## 1. Development and bench (phase 1, chk B)
- [ ] ESP32-S3-WROOM-1-N16R8 board (have) [esp]
- [ ] USB cable to the board's UART port (CH343, `/dev/ttyACM0`) [dev]
- [ ] MAX485-M breakout module (have) [max485]
- [ ] Jumper wires / breadboard (TX->DI, RO->RX, DE+/RE->DE GPIO, GND, VCC) [arch s4, chk B.1]
- [ ] 10 kOhm resistor DE -> GND (if not on the module) [arch s4, chk B.1/B.2]
- ~~RO -> RX level shift, e.g. divider 10 kOhm + 20 kOhm~~ (rejected, arch s4)
- [x] Bench RX 2026-11-27: BZX55C5V1 (used forward as a diode) + 2 x 10 kOhm pull-up to 3.3 V (bench only; superseded by RO direct at 3.3 V) [arch s4]
- [ ] Module VCC from the ESP board 3V3 pin [arch s4]
- [ ] Multimeter (DC volts, ohms, continuity) [chk B.2, B.4, B.6]
- [ ] Optional: second RS485 or USB-UART adapter for the latched run [chk B.14]
- [ ] Laptop: WSL2 + usbipd-win, ESP-IDF v6.0.2, serial terminal with log saving [dev, chk B.3]

## 2. On site, phase-1 probe (chk A, C, D)
- [ ] Node from section 1, fully wired, flashed with the probe image fw `6654669-dirty` (phase-1 code b8ad00d) [chk header]
- [ ] Module: the current MAX485-M (user decision 2026-11-27, D23 bench-only rule overridden), VCC from the ESP 3V3 pin, R7 120 Ohm fitted [arch s4, s6 OS1, chk header]
- [ ] 3 x 10 kOhm: 1 DE pull-down + 2 in series as the RX pull-up (20 kOhm to 3.3 V); RO direct to GPIO4 (no diode) [arch s4, s6 OS4]
- [ ] Laptop with serial console, saving the complete output (also powers the node via USB) [chk D.2, arch s4 "normal USB power"]
- [ ] USB cable (long enough to reach the panel) (inferred)
- [ ] Multimeter: continuity A-A / B-B, resistance A-B and "-"-CP, DC volts "-"/A/B vs node GND [chk C.2-C.4]
- [ ] Short leads from the node to one A, one B and "-" of the "A A B B -" block; no star [ekw, arch s4, chk D.1]
- ~~Your separate 120 Ohm resistor~~ NOT used on site (R7 is fitted on the MAX485-M) [arch s4, chk C.3, D.1]
- [ ] Small screwdriver for the terminal block (inferred)
- [ ] Phone/camera to photograph both terminal blocks before and after [chk C.1, D.11]
- [ ] Printed checklist + measurement log template [chk header]
- Rules, not items: never touch "+ A B -" or CP [chk A.2]; node GND to "-" only after "-", A, B measured within -7..+12 V of node GND [arch s4, chk A.3]

## 3. Matter / controllers (in place, for completeness)
- [x] 2.4 GHz Wi-Fi: ASUS RT-AC88U, IPv6 Native, Roaming assistant off, AP isolation off [dev, setup 2026-11-25]
- [x] Synology NAS with `python-matter-server` container (host network; back up `/data`) [dev, setup 2026-11-25]
- [x] Home Assistant Core (Docker on the NAS) [dev]
- [x] Android phone with HA app + Google Play Services [dev, setup 2026-11-25]
- [ ] Optional: Apple TV / iPhone for Apple Home (D7 pending) [dev, arch s8]
- [ ] Optional: chip-tool host (O7, D4 IM status code) [arch s8]
- [ ] Later on site: SmartThings hub acceptance (phase 2b/3) [dev]

## 4. Final deployment
- [ ] ESP32-S3-WROOM-1-N16R8 board + **MAX3485 (3.3 V) module** per the buying criteria (D23, arch s8) [esp, max485, arch s4, s8]
- [ ] 10 kOhm DE pull-down; RO direct to GPIO4; module VCC from the ESP 3V3 pin [arch s8 "Wiring"]
- [ ] 120 Ohm termination: only if the phase-1 measurement / error rate calls for it [arch s4, topo item 3]
- [ ] Power supply for the node: **to decide (open question)**; only phase-1 power is decided (USB) [arch s4]
- [ ] Isolation: whether the panel's low-voltage side is isolated from mains is **unknown** [arch s4, s8]; need for isolation / USB isolator **to decide (open question)** (isolator was declined for phase 1) [arch s4]
- [ ] Enclosure: Case V3.0 (user Fusion design, `enclosure/v3.0`), PETG or ASA, not PLA; never mains inside (prototype; accepted version `TBD (027)`) [`concepts/productization` E]
- [ ] Bus cable to "A A B B -" (type, length, twisted pair, shield): **to decide (open question)**; wiki only says short leads, no star [arch s4]
- [ ] Mounting location / method: **to decide (open question)** (not in wiki)
- [ ] Bias resistors on the line: **to decide** after phase 1 (module R5/R6/R8 unknown) [arch s4, max485]
- [ ] Access to BOOT button (factory reset = hold GPIO0 5 s) [arch s7] (access requirement inferred)
- [ ] Wi-Fi coverage at the panel (2.4 GHz; board ran at -81 dBm on one AP) [dev] (coverage need inferred)

## 5. Product build (per unit)

Audience: builder. Status as of 2026-12-01 (task 026, partial pass). Sources: wiki `concepts/productization` D / E, `concepts/firmware-architecture` s4 / s6 (D23 amended 2026-11-30, PR10) / s8, `entities/yd-esp32-s3-coreboard`, `entities/max485`, `concepts/node-power-supply`. Wiring: [wiring.md](wiring.md). Hard rules: first block of [wiring.md](wiring.md). *(external)* = generic product class, no product chosen. `TBD (x)` = open, `x` decides.

### 5.1 Current build (YD board + MAX485-M at 3.3 V)

| Item | Qty | Spec / product | Status | Source |
|---|---|---|---|---|
| Board | 1 | ESP32-S3 N16R8 dev board; printed "ESP32-S3-N16R8"; identity as YD-ESP32-S3-COREBOARD is *inferred* ([board page](../../hardware/boards/yd-esp32-s3-n16r8/board.md)) | have | `entities/yd-esp32-s3-coreboard` |
| RS485 module | 1 | MAX485-M breakout, run at 3.3 V from the board 3V3 pin ([module page](../../hardware/rs485/max485-m.md)) | have | `entities/max485`; arch s6 D23 amended, PR10 |
| Resistor | 1 | 10 kΩ, DE + /RE to GND (single). Tolerance / power rating: TBD (user) | TBD (user) | arch s4, s6 D8 |
| Screw-terminal breakout for the board | 1 | *(external)* product and fit TBD (user, fit test) | TBD (user) | `concepts/productization` D |
| Dupont leads | TBD (count depends on the breakout) | *(external)* length and colours TBD (worksheet W8 / user) | TBD (user) | `concepts/productization` D |
| Pluggable 2-pole terminal (A / B) at the case wall | 1 | *(external)* product and outline TBD (worksheet W9) | TBD (user) | `concepts/productization` D |
| Power supply | 1 | TBD (hw-power). Proposal, not decided: 5 V into the USB-C "COM" port | TBD (hw-power) | `concepts/node-power-supply` Options 1 |
| Case | 1 | Case V3.0 (user Fusion design, [`enclosure/v3.0`](../../enclosure/v3.0/README.md)), PETG or ASA, not PLA; never mains inside | prototype (accepted version TBD (027), after final 026) | `concepts/productization` E |
| Carrier plate | 1 | user Fusion design, next case version (Q4) | TBD (027) | `concepts/productization` E |
| Label | 1 | paper sticker in the case recess, size TBD (task 024; worksheet W7) | TBD (024) | `concepts/productization` B (PD11) |
| Bus cable to the panel "A A B B -" | 1 | type, length, twisted, shield TBD (worksheet W8). Wiki only says short leads, no star | TBD (user) | arch s4 |

### 5.2 MAX3485 variant (3.3 V option)

Same wiring logic, no firmware change (arch s8 "Wiring"). Rows not listed differ in nothing from 5.1.

| Item | Qty | Spec / product | Status | Source |
|---|---|---|---|---|
| Board | 1 | as 5.1 | have | as 5.1 |
| RS485 module | 1 | MAX3485 (3.3 V) module per the buying criteria and arrival tests ([module page](../../hardware/rs485/max3485.md)). Product TBD | TBD (user choice) | arch s8 |
| Resistor | 1 | 10 kΩ DE + /RE to GND, as 5.1 | TBD (user) | arch s8 "Wiring" |
| Screw-terminal breakout | 1 | as 5.1 | TBD (user) | as 5.1 |
| Dupont leads | TBD | as 5.1 | TBD (user) | as 5.1 |
| Pluggable 2-pole terminal | 1 | as 5.1 | TBD (user) | as 5.1 |
| Power supply | 1 | as 5.1 | TBD (hw-power) | as 5.1 |
| Case | 1 | as 5.1; module outline TBD (worksheet W3) | TBD (027) | as 5.1 |
| Label | 1 | as 5.1 | TBD (024) | as 5.1 |
| Bus cable | 1 | as 5.1 | TBD (user) | as 5.1 |
| Separate 120 Ω | 0 or 1 | TBD (MAX3485 choice, s4 termination rule: depends on the module's own termination) | TBD (MAX3485 choice) | arch s4 "Termination" |

### TBD list (this section)
- Resistor tolerance / power rating (user).
- Screw-terminal breakout product and fit (user).
- Dupont lead count, length, colours (user).
- Pluggable terminal product and outline (user, worksheet W9).
- Power supply and location (hw-power).
- Case (027), label size (024).
- Bus cable type, length, twisted, shield (user, worksheet W8).
- MAX3485 module product (user choice); separate 120 Ω need (MAX3485 choice).
