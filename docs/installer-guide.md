# Installer guide

Short path: [cookbook](cookbook.md)

**Audience:** the person who wires and installs the node at the panel.
**Status:** DRAFT. Values marked `TBD (<source>)` wait for the power decision, the location decision, task 023 / 024 or the install acceptance. The list is at the end.
Not certified. Not audited. Hobby / small batch.

## 1. Hard rules (read first)

Each rule names its source. "RESUME" = `RESUME.md`, section "Hard rules for bench and site". Wiki pages are in `Knowledgebase/wiki/`.

1. **Never touch "+ A B -" or CP.**
   Source: RESUME; wiki `concepts/node-power-supply`, "User constraints".
2. **Connect or disconnect A/B only with the node unpowered and mains off.**
   Source: RESUME (first bullet).
3. **No flashing, no BOOT press and no held RST while A/B are wired.**
   Flash only with A/B disconnected.
   Source: RESUME (first bullet, W4 amended 2026-11-28).
4. **Press BOOT only while the node is running.
   Never hold BOOT while powering up or resetting.**
   Reason: BOOT held at power-up or reset means download mode.
   With the current MAX485-M module the transmitter may then stay enabled on a wired bus *(inferred)*.
   Source: RESUME ("Press BOOT only while the node is running"); wiki `concepts/productization` section B ("New hazard"); wiki `entities/max485`, "Consequences" and `concepts/firmware-architecture` section 8 (OS2 risk).
5. **Factory reset only with A/B disconnected.**
   This holds until the bench test 024 T1.5 gives its result.
   Then: `TBD (024 T1.5)`.
   Reason: the reset restarts while BOOT is still held, so a restart into download mode is possible *(inferred, open)*.
   Source: RESUME ("Provisional (2026-11-30, until spec 024 T1.5)"); wiki `concepts/productization` section B ("Safety finding"); decision D3 in `tasks/025-product-docs.md`.
6. **Module VCC comes from the board 3V3 pin. Never 5 V.**
   Reason: RO goes straight to GPIO4. 5 V on RO would put a 5 V level on the GPIO.
   Source: RESUME (OS4); wiki `concepts/firmware-architecture` section 4 ("On-site phase-1 wiring").
7. **Never connect the node GND to PE (protective earth).**
   Source: wiki `concepts/node-power-supply`, "Risks" (floating GND).
8. **Node GND to "-": `TBD (022 I1, open)`.**
   As run on 2026-11-28 it was **not connected**.
   Do not connect it on your own.
   Source: wiki `entities/ekwhctrl1`, "This installation" (2026-11-28 entries); wiki `concepts/node-power-supply`, "Risks".
9. **Mains work only by a qualified person, with mains disconnected at the master switch and checked dead.**
   Source: Daikin installation manual N420384A p1, as cited in wiki `concepts/node-power-supply`, "Daikin N420384A manuals".
10. **Keep the bus cable separate from power cables.**
    Source: Daikin installation manual N420384A p3, as cited in wiki `concepts/node-power-supply`, "Daikin N420384A manuals".
11. **No mains inside the printed case.**
    Reason: the printed case is not flame-rated.
    Source: wiki `concepts/productization` section E.

## 2. What is connected

1. One "A" and one "B" of the "A A B B -" block on the EKWHCTRL1 panel. Nothing else.
2. The wiring is **crossed**, as run on site:
   - module A goes to panel "B";
   - module B goes to panel "A".
3. Any A and any B terminal works (the doubled terminals are continuous).
4. The panel address is 01.
5. Nothing else is on that port.

Source: wiki `entities/ekwhctrl1`, "This installation" (D.1, D.2, C.2, address 01); `concepts/firmware-architecture` section 4.

## 3. Parts and wiring

- Parts list: [`docs/hardware/BOM.md`](hardware/BOM.md) (task 026).
- Wiring and pin table: [`docs/hardware/wiring.md`](hardware/wiring.md) (task 026).
- The pin table is not repeated here.

## 4. Power

`TBD (hw-power decision)`. Nothing is decided.

Options under evaluation, not instructions: see wiki `concepts/node-power-supply`, "Options".

Known cautions that hold for every option:
- Never use "+" or "-" of "+ A B -" (rule 1).
- Never tie the node GND to PE (rule 7).
- Keep the node supply away from the bus cable (rule 10).

## 5. Location and Wi-Fi

1. Location: `TBD (hw-power location)`.
2. The node uses 2.4 GHz Wi-Fi only.
3. Target signal: better than about -70 dBm at the node *(external rule of thumb, as in the wiki)*.
4. Measure the signal at the spot before you fix anything. Use the phone on the target SSID.

Source: wiki `concepts/dev-environment` ("SmartThings commissioning gotchas"); `concepts/node-power-supply`, Gaps item 14.

## 6. Install steps

Follow `docs/production/install-checklist.md`, sections S (site install) and R (read acceptance).
Status of that file: `TBD (022)`. It is not in the repository yet. This guide does not copy its steps.

## 7. Fallback

1. If anything looks wrong, unplug the node. The panel works alone (D.11 / F.3 as named in `tasks/025-product-docs.md`; the wiki records the panel as the slave on the port, `entities/ekwhctrl1`). Connector work still follows rule 2.
2. To go back to the read-only image: [`docs/flashing.md`](flashing.md), variant RO. Flash only with A/B disconnected (rule 3).

## TBDs in this file
- Rule 5, after the test: `TBD (024 T1.5)`.
- Rule 8, node GND to "-": `TBD (022 I1, open)`.
- Power (section 4): `TBD (hw-power decision)`.
- Location (section 5): `TBD (hw-power location)`.
- `docs/production/install-checklist.md` does not exist yet: `TBD (022)`.
- Enclosure and case-wall connector: `TBD (task 027)`.
