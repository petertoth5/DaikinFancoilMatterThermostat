# Board: yd-esp32-s3-n16r8

Audience: builder and maintainer. This page is the template for every new board (copy it, see [hardware/README.md](../../README.md)). Status 2026-12-01 (task 026 partial pass). Wiki: [yd-esp32-s3-coreboard](../../../Knowledgebase/wiki/entities/yd-esp32-s3-coreboard.md) = yd; [esp32-s3-wroom-1](../../../Knowledgebase/wiki/entities/esp32-s3-wroom-1.md) = esp; [firmware-architecture](../../../Knowledgebase/wiki/concepts/firmware-architecture.md) = arch.

## Identity
- Dev board carrying the ESP32-S3-WROOM-1-N16R8 module (16 MB flash, 8 MB octal PSRAM; esp).
- The schematic match with "YD-ESP32-S3-COREBOARD" (schematic dated 2022/6/1) is **inferred** (yd): the board was bought as Hestore 10048120, both raw documents carry that number, and the observations agree (empty "IN-OUT" bridge, USB-C labels "COM" / "USB", CH343 console). The PCB prints **"ESP32-S3-N16R8"**: no "YD-ESP32-S3-COREBOARD", no "-M" (user observation 2026-11-28).
- The brief's "-M" suffix is unresolved (esp).

## Firmware overlay
- Path: `firmware/matter/boards/yd-esp32-s3-n16r8/sdkconfig.board` - `TBD (023)` (not written yet; the planned content is from spec 023).
- Id: `yd-esp32-s3-n16r8`.
- Pins: TX 5, RX 4, DE 6 (see "Pins used").
- Changing the overlay is **bus-touching** and needs a `firmware-reviewer` pass.

## Connectors (yd)
| Item | What | Note |
|---|---|---|
| USB-C "COM" | USB1, CH343P (U2) -> UART0 (GPIO43/44); RTS / DTR auto-program to CHIP_PU and GPIO0; `/dev/ttyACM0` | mapping COM = USB1 *inferred* from the labels and the schematic |
| USB-C "USB" | USB2, native USB (GPIO19 D-, GPIO20 D+) | *inferred* |
| J1, J2 | 22-pin headers | full lists in the schematic source page |
| J1-1/2 | VDD33 (3V3 out) | |
| J1-3 | CHIP_PU | |
| J1-4/5/6 | GPIO4/5/6 | bus RX / TX / DE |
| J1-21 | "5V", **input only** (behind D3, "IN-OUT" bridge open) | |
| J1-22 | GND | |
| J2-2/3 | U0TXD / U0RXD | |
| J2-14 | GPIO0 | |
| J2-16 | GPIO48 | |
| J2-19/20 | GPIO20 / GPIO19 | |
| J2-1/21/22 | GND | |

## Pins used (arch s4; yd)
| GPIO | Header | Use |
|---|---|---|
| 5 | J1-5 | bus TX -> DI |
| 4 | J1-4 | bus RX <- RO |
| 6 | J1-6 | RTS -> DE + /RE (10 kΩ to GND) |

On the board these go only to J1-4/5/6, with no on-board pulls or loads (yd). Wiring and rules: [wiring.md](../../../docs/hardware/wiring.md). The reset state of GPIO4/5/6 (high-Z) is user-reported and unverified (esp).

## Pins to avoid (arch s4 "GPIO", sourced 2026-11-28)
| GPIO | Reason |
|---|---|
| 0, 3, 45, 46 | strapping (GPIO0 = BOOT button and auto-program line) |
| 19, 20 | USB D- / D+, wired to the native USB connector |
| 26-32 | not module pins (flash, inferred) |
| 33, 34 | not module pins |
| 35, 36, 37 | octal PSRAM on R8; broken out on J2-13/12/11 anyway, hazard |
| 43, 44 | UART0 console via the CH343 |
| 48 | on-board WS2812 RGB LED via 0 Ω "RGB" |
| 39-42 | default to JTAG (minor) |

GPIOs are not 5 V tolerant *(inferred)*: V_IH max about 3.6 V (yd, esp).

## Power path and limits (yd)
- USB1 / USB2 VBUS and J1-21 each go through a "D26" diode to the 5V net; 5V -> AMS1117-3.3 (U3) -> VDD33 (module, J1-1/2, CH343P VIO, LEDs, WS2812).
- J1-1/2 3V3 is tied directly to the AMS1117 output, **unprotected**: never feed power into it.
- Power input for the product: `TBD (hw-power)`. See [node-power-supply](../../../Knowledgebase/wiki/concepts/node-power-supply.md).
- **Not stated:** D26 diode type / drop, AMS1117 current, 3V3 pin budget, J1-21 input voltage range, USB-C CC pull-downs.
- Module supply 3.0-3.6 V, external supply at least 0.5 A, Wi-Fi TX peak 355 mA (esp).
- Ambient limit of the N16R8 module: -40 to 65 °C (esp).

## BOOT / RST
- **BOOT = GPIO0 = strapping pin** (yd). BOOT held during power-up enters download mode *(inferred, wiki productization B)*; the MAX485-M driver may then stay enabled on a wired bus (arch s8 boot-window risk, accepted by the user). **Press BOOT only while the node is running**, never while powering up or resetting.
- **No flashing, BOOT or held RST with A / B wired; flash only with A / B disconnected** (`RESUME.md` hard rules, first bullet). Same as `docs/installer-guide.md` hard rules 3-5.
- BOOT held 5 s = factory reset (D6, untested on a device). Until task 024 T1.5, **factory reset only with A / B disconnected** (RESUME "Provisional").
- RST (CHIP_PU to GND): never hold it while A / B are wired.

## LEDs (yd)
- PWR: red, 680 Ω on VDD33 (3V3).
- TX1 / RX1: blue, on U0TXD / U0RXD (UART0).
- RGB: WS2812B on GPIO48 via 0 Ω "RGB".

## Antenna
- PCB antenna on the module (esp; keep-out PDF p11 / p44). In the case keep the antenna end at a wall, away from metal and mains (wiki productization E, node-power-supply). Keep-out size: `TBD (027 design choice)`.

## Dimensions and mounting
`TBD (worksheet W1)`: board outline, thickness, hole positions, connector and button positions, header pitch. The wiki states none of them.

## Open questions (yd)
- Is "USB-OTG" populated? (not asked)
- Board revision (schematic revision "*") not confirmed on the board.
- The "Not stated" items under "Power path and limits".

## TBD list
- Overlay file: TBD (023).
- Dimensions, holes, positions: TBD (worksheet W1).
- Power input: TBD (hw-power).
- Antenna keep-out size: TBD (027).
- Open questions above: TBD (user / datasheet).
