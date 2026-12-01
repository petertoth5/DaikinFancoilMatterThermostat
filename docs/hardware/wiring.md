# Wiring: node board + RS485 module

Audience: builder (assembles the node). Installers also read the installer guide (`docs/installer-guide.md`, task 025). Status 2026-12-01: partial pass of task 026; items marked `TBD (...)` wait for the final pass.

Wiki sources: arch s4 = [firmware-architecture s4](../../Knowledgebase/wiki/concepts/firmware-architecture.md) ("Hardware wiring", "On-site phase-1 wiring" as amended 2026-11-28); arch s6 / s8 = the same page, sections 6 and 8; yd = [yd-esp32-s3-coreboard](../../Knowledgebase/wiki/entities/yd-esp32-s3-coreboard.md); max485 = [max485](../../Knowledgebase/wiki/entities/max485.md); ekw = [ekwhctrl1](../../Knowledgebase/wiki/entities/ekwhctrl1.md); topo = [bus-topology](../../Knowledgebase/wiki/concepts/bus-topology.md); prod = [productization](../../Knowledgebase/wiki/concepts/productization.md).

## 1. Rules (read first)

> **STOP. Hard rules.**
> 1. **Never touch "+ A B -" or CP** on the panel. The node connects only to "A A B B -" (one A, one B).
> 2. Connect or disconnect A / B **only with the node unpowered and mains off.**
> 3. **No flashing, BOOT or held RST with A / B wired; flash only with A / B disconnected** (RESUME hard rules, first bullet).
> 3a. **Press BOOT only while the node is running**, never while powering up or resetting (RESUME hard rules, "Provisional").
> 4. Module VCC = **3.3 V from the board 3V3 pin, never 5 V**, because RO goes **direct** to GPIO4 (arch s6 OS4, D13). A 5 V module on this wiring would put 5 V on GPIO4.
> 5. DE and /RE are tied and have a **single 10 kΩ pull-down** to GND (arch s6 D8). No other external resistor on GPIO4/5/6, A or B.
> 6. Node GND to the panel "-": **TBD (022 I1)**. Not connected as run on site. Never connect GND to PE (source: [node-power-supply](../../Knowledgebase/wiki/concepts/node-power-supply.md) section 4 "Risks", "Floating GND").
> 7. **Never mains inside the printed case.**
> 8. **Factory reset (BOOT held 5 s) only with A / B disconnected**, until task 024 T1.5 is measured (RESUME hard rules, "Provisional"). Same as `docs/installer-guide.md` hard rules 3-5.
> 9. **Never run an image without the early DE hold (the 2a Matter image) with A / B wired** (RESUME OS5). After a site run, disconnect A / B first, then re-flash.

## 2. Pin table, MAX485-M (current build)

Board = YD board header J1. Module pin names as on the MAX485-M ([max485](../../hardware/rs485/max485-m.md)). Wiring is the on-site wiring as amended 2026-11-28.

| Board pin | Signal | Module pin | Note | Wiki |
|---|---|---|---|---|
| J1-5 GPIO5 | UART TX | DI | | yd Connectors (J1-4/5/6 = GPIO4/5/6); arch s4 GPIO |
| J1-4 GPIO4 | UART RX | RO | direct; the module's R1 pull-up only *(inferred)*; do not add an external RO pull-up or divider | arch s4 "On-site phase-1 wiring" (amended 2026-11-28; live-bus behaviour inferred); arch s6 OS4; max485 B.2 (R1 designator, RO pull-up) |
| J1-6 GPIO6 | RTS -> DE | DE + /RE tied | 10 kΩ to GND (single) | arch s4 "DE and /RE tied ... 10 kΩ pull-down"; arch s6 D8 |
| J1-1 or J1-2 (same 3V3 net, one wire) 3V3 | VCC | VCC | never 5 V | yd Connectors (J1-1/2 VDD33); arch s4 on-site wiring; arch s6 OS4 |
| J1-22 GND | GND | GND | | yd Connectors (J1-22 GND) |

Module bus side (module -> panel "A A B B -"):

| Module | Panel | Note | Wiki |
|---|---|---|---|
| A | "B" | crossed; either B terminal | ekw "This installation" (D.1 / D.2 2026-11-28); topo C.2-C.5 / D.1 |
| B | "A" | crossed; either A terminal | same |
| termination | R7 120 Ω fitted, no separate 120 Ω | panel has none *(inferred from the measurement, A-B about 135 kΩ)* | arch s4 "Termination" (on-site rule); max485 B.2; ekw C.3 |
| GND -> "-" | not connected | TBD (022 I1) | arch s4 (node GND to "-"); ekw |
| CP | **do not connect** | | arch s4 |

Panel block layout ([ekw](../../Knowledgebase/wiki/entities/ekwhctrl1.md)): 6-way "[contact] A A B B -". Doubled A and B are continuous (any A, any B). Which physical terminals were used on site: not recorded.

The module's header order, and which header carries VCC / GND / A / B, are `TBD (worksheet W2)` (wiki: only "GND" readable, rest inferred). The module's logic header order (`max485-m.md` lists RO, RE, DE, DI) must be read from the module's silkscreen; the module pin column above is not that order.

## 3. Pin table, MAX3485 variant

The same logic wiring (arch s8 "Wiring" with the 3.3 V module: RO direct to GPIO4, DI direct from GPIO5, DE+ and /RE to GPIO6 with 10 kΩ to GND, VCC from 3V3; no firmware change).

| Board pin | Signal | Module pin | Note | Wiki |
|---|---|---|---|---|
| J1-5 GPIO5 | UART TX | DI | direct | arch s8 "Wiring" |
| J1-4 GPIO4 | UART RX | RO | direct | arch s8 "Wiring" |
| J1-6 GPIO6 | RTS -> DE | DE+ and /RE | 10 kΩ to GND; the module must have no DE / /RE pull-up (arrival test) | arch s8 "Wiring", "Buying criteria" |
| J1-1 or J1-2 (same 3V3 net, one wire) 3V3 | VCC | VCC | | arch s8 "Wiring" |
| J1-22 GND | GND | GND | | yd Connectors |

- Module pin names and header order: `TBD (MAX3485 choice, worksheet W3)`.
- Termination: `TBD (MAX3485 choice; s4 termination rule)`. A fixed 120 Ω is only acceptable if the panel end is also about 120 Ω; the panel measured about 135 kΩ (no termination), so decide with the chosen module (arch s8 "Buying criteria", arch s4 "Termination").
- Bus polarity: crossed as on site (module A -> panel "B", module B -> panel "A") unless the new module's labelling differs: `TBD (arrival test)`.
- Product and arrival tests: [max3485 page](../../hardware/rs485/max3485.md).

## 4. No-soldering build (prod D)

Generic items *(external)*; no product chosen, fit not confirmed.
1. A screw-terminal breakout for the board: product and fit `TBD (user, fit test)`.
2. The 10 kΩ resistor between two terminals (GPIO6 and GND). Dupont leads to the module.
3. A pluggable 2-pole A / B terminal at the case wall: product `TBD (worksheet W9)`.
4. Short leads from the node to one A and one B; no star (arch s4 on-site rule, [ekw](../../Knowledgebase/wiki/entities/ekwhctrl1.md)). Cable lengths `TBD`; colours `TBD`.
5. Bill of materials: [BOM section 5](BOM.md).

## 5. Power input

`TBD (hw-power)`. Proposal, not decided: 5 V into the USB-C port labelled "COM" ([node-power-supply Options 1](../../Knowledgebase/wiki/concepts/node-power-supply.md); the "COM" = CH343 UART mapping is inferred, [yd](../../Knowledgebase/wiki/entities/yd-esp32-s3-coreboard.md)). Do not feed 5 V to the module. The header "5V" pin J1-21 is an input only (IN-OUT bridge open).

## 6. Diagrams (WireViz)

Source files (edited by hand):
- MAX485-M: [wiring.yml](wiring.yml)
- MAX3485: [wiring-max3485.yml](wiring-max3485.yml)

Rendered SVGs (generated by WireViz, committed per H1, not edited by hand): **not rendered yet**, `TBD (WireViz not installed on the author's host; the user installs it, PD6)`. Once rendered they are `wiring.svg` and `wiring-max3485.svg` in this folder. In the diagrams CP is labelled "do not connect", and the crossed A / B is the two wires between the case-wall terminal and the panel block.

Install and render (host tool for docs only, *external*; not part of the firmware):
```
sudo apt install graphviz          # Graphviz (dot)
pipx install wireviz               # or: python3 -m pip install --user wireviz
cd <repo root>
wireviz docs/hardware/wiring.yml
wireviz docs/hardware/wiring-max3485.yml
```
WireViz writes `.svg`, `.png`, `.html` and a BOM `.tsv` next to the input. Commit only the `.svg` files. Re-render whenever a YAML file changes.

## TBD list
- Node GND to panel "-": TBD (022 I1).
- MAX3485 module product, pin names, termination, bus polarity: TBD (user choice, arrival tests).
- Module header order (VCC / GND / A / B positions): TBD (worksheet W2 / W3).
- Screw-terminal breakout product and fit: TBD (user).
- Pluggable terminal product: TBD (worksheet W9).
- Cable lengths, wire colours, bus cable type: TBD (user, worksheet W8).
- Power input: TBD (hw-power).
- Rendered SVGs: pending WireViz install (user, PD6).
