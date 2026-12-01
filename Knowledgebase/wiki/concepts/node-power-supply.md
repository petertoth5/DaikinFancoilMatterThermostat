---
title: Node power supply (hw-power track)
type: concept
sources: ["EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf", "EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf", "ESP32-S3-DEV-N16R8-US_EN_10048120.pdf", "ESP32-S3-DEV-N16R8-US_EN_10048120 (1).pdf", "MAX485-M_EN_10035508.pdf", "EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf", "20261128_184923.jpg", "20261128_185009.jpg"]
updated: 2026-12-01
---

# Node power supply (hw-power track)

## Goal / scope
How to power the Matter node (dev board [[entities/yd-esp32-s3-coreboard]] with [[entities/esp32-s3-wroom-1]] + RS485 module [[entities/max485]]) when it is built in, hidden, in the final installation next to the [[entities/ekwhctrl1]] panel.

This is a **separate hardware track ("hw-power")**, kept apart from the software work at the user's request (2026-11-29, user-reported, not in raw). It does **not** change the firmware or the firmware design ([[concepts/firmware-architecture]]). Log entries for this track are tagged `hw-power` in [log.md](../log.md); the track has its own section and start prompt in `RESUME.md`.

The production track [[concepts/productization]] (2026-11-30) consumes this track's decision: installer guide, BOM, enclosure (P4 / P5) wait for the location + supply choice.

## User constraints and answers (user-reported, not in raw)
- **2026-11-29:** hiding location **not decided yet**. *(Superseded 2026-12-01: location decided, see Decisions.)*
- **2026-11-29:** power available: the user answered "mains L/N in the box", "wall socket nearby" and "don't know yet", i.e. still **to be checked on site**.
- **2026-11-29:** the user **can do mains wiring himself**.
- **2026-11-28 (already recorded, [[entities/yd-esp32-s3-coreboard]] Power path):** ~~the user **cannot solder**.~~ *Corrected 2026-12-01 (user, chat, relayed by the orchestrator, not in raw): can solder, not preferred* (user: "One correction. I can do soldering. Just not preferred, but it is possible."). Soldering is a **preference against**, not a hard exclusion. Where this page used "cannot solder" as a reason (Options §1 J1-21, §2 row A′, §5.3 excluded list), the reason is annotated as corrected. Decisions H1–H4 and D-P1..D-P5 are unchanged.
- **2026-11-29:** records for this track: own wiki page (this page), log entries tagged `hw-power`, own `RESUME.md` section.
- **2026-12-01 (AskUserQuestion, relayed by the orchestrator, not in raw):**
  - Nearest wall socket (Gaps item 13): **not determined yet**. User: "if there is the possibility to use the 230V power in the wall box behind the thermostat I would go to that direction if possible. Is there any power supply that can fit into this setup?"
  - Mains in the panel's wall box (Gaps items 2 / 11, Conflict D1): **"don't know yet"**, to be checked on site with mains off.
  - Supply preference: the user **leans to option A** (enclosed AC/DC module in its own rated box, Options §2), using the 230 V from the panel wall box if present. This is a **preference, not a decision** (see Decisions). *(Superseded 2026-12-01 by user decision H2: architecture (iv) = option B in §2 terms, see Decisions.)*
- Existing hard rule (RESUME.md "Hard rules", [[concepts/firmware-architecture]]): **never touch "+ A B -" or CP**.

## Facts from sources
All facts below come from the `datasheet-reader` report of 2026-11-29, **visually verified** (PDF pages read as images).

### ESP32-S3-WROOM-1 module ([[sources/esp32-s3-wroom-1-datasheet]])
- VDD33 recommended **3.0–3.6 V**; absolute maximum **3.6 V** (PDF p30, Table 10 / Table 9).
- External power supply current **≥ 0.5 A** (PDF p30, Table 10).
- Wi-Fi TX peak **355 mA** at 802.11b, 20.5 dBm (PDF p31, Table 12); RX **95–97 mA** (Table 12).
- Modem-sleep up to **107.9 mA** at 240 MHz (PDF p32, Table 13).
- N16R8 ambient temperature **−40…65 °C** (PDF p4, §1.2).
- **No average Wi-Fi-connected current** is given.

### Dev board power path ([[sources/yd-esp32-s3-coreboard-schematic]], SCH PDF p2)
- **AMS1117-3.3 (U3)** fed from the **5V net**.
- 5 V sources **USB1 / USB2 / J1-21** each come through a **D26** diode; J1-21 through **D3** with the "IN-OUT" link open (bridge empty, user 2026-11-28, see [[entities/yd-esp32-s3-coreboard]]).
- The **3V3 header J1-1/2** is tied **directly to the AMS1117 output, without protection**.
- **No input ratings** are stated (no input voltage range, no current limits).

### MAX485 chip ([[sources/max485-datasheet]])
- VCC **5 V ±5 %**, absolute maximum **12 V** (PDF p3).
- ICC **300–900 µA** (PDF p4).
- **Module (MAX485-M breakout) ratings are not stated.**

### Daikin N420384A manuals ([[sources/n420384a-english]], [[sources/n420384a-modbus-rtu]], same content in both files)
- Work by **"qualified personnel"** with PPE; **disconnect mains at the master switch** and check there is **no voltage** before working (p1).
- **"Keeping the bipolar cable separate from power supply cables"** (p3).
- The only mains rating given is the fancoil PCB **"L-N 230 V/50 Hz"** (p2 legend).
- Y1 valve output **230 V/50 Hz 1 A** (p2).
- No L/N terminal and no mains rating is shown for the EKWHCTRL1 panel (see Conflict D1).

### Daikin N420250A-06 manual ([[sources/n420250a-installation-manual]]; `datasheet-reader` 2026-12-01, all pages read as images)
- **Panel supply (p13 §4.4):** "connect the + and - power terminals on the wall mounted terminal block, 5V DC, to one of the boards EKWHCTRL0, respecting polarity." The "+" / "-" are those of the panel's "+ A B -" block (p13 figure: 4 wires panel "+ A B -" → first N540022B "+ A B -").
- **p13 figure:** L / N + "230V" go only to the fancoil boards (terminals 4 / 2); **no L / N on the wall control**.
- **Cable separation (p13):** "using a suitable two-core cable for serial connections RS485 keeping the power supply cables separate."
- **Panel location (p11):** "away from doors and/or windows and from heat sources (radiators, fan coils, hobs, direct sunlight), on internal walls and around 1.5m from the floor"; no distance given. A node dissipating ≈ 1 W *(inferred, Options §1 "Heat")* beside the panel is a small heat source; this rule is relevant to the node's distance from the panel *(inferred)*.
- **Safety (p4 §1.1):** modifying or tampering with the appliance is forbidden; the manual is for the qualified, authorised installer only.
- **No dimensions** of the panel anywhere in the manual.

## Conflict D1: does the EKWHCTRL1 panel have an L/N supply? (open, not resolved)
- **Wiki (pre-existing):** [[entities/ekwhctrl1]] (line 15) said the panel "Also has a CP presence terminal and L/N supply".
- **Raw, `datasheet-reader` 2026-11-29 (both manuals, visually verified):** no L/N terminal and no mains rating on the panel. In the p3 figure, L/N goes to the fancoil PCB N540022B ([[entities/inn-fr-b32]]); the panel shows only "+ A B -", "A A B B -" and CP. How the panel is powered is **not stated**. Supply via "+" / "-" of "+ A B -" from the fancoil board is *(inferred)*.
- **User (2026-11-29, user-reported, not in raw):** mains **L/N is in the box**.
- These are not necessarily contradictory (mains could be in the wall box without being a panel terminal) *(inferred)*, but this is not verified. Recorded, not resolved; to be checked on site.
- **Update 2026-12-01 ([[sources/n420250a-installation-manual]] p13, visually verified):** the panel is powered with **5 V DC** on its "+" / "-" terminals from an EKWHCTRL0 board, and the p13 figure shows no L / N on the panel. This **answers the raw gap "how the panel is powered"** and confirms the earlier *(inferred)* "+" / "-" supply, now sourced (the EKWHCTRL0 board = N540022B = [[entities/inn-fr-b32]] *(inferred)*). It **neither confirms nor excludes** the user's report of mains L / N in the wall box (a pass-through is not shown). **D1 stays open on that point** (Gaps items 2 / 11).
- **User 2026-12-01 (user-reported, not in raw):** mains in the panel's wall box: "don't know yet", to be checked on site with mains off. **D1 stays open.**

## Gaps / open questions
1. ~~What powers the EKWHCTRL1, and what voltage is on "+" / "-"?~~ **Answered from raw 2026-12-01:** 5 V DC on "+" / "-" from an EKWHCTRL0 board ([[sources/n420250a-installation-manual]] p13; see Conflict D1 update). Not measured, and measuring it means touching "+ A B -", which the hard rule forbids. Powering the node from "+ A B -" stays **excluded** by the same rule (and the 5 V budget of the fancoil board is not stated).
2. Is mains really in the panel's wall box? Wire colours, whether a neutral is present, which breaker, space and depth. *(User 2026-12-01: "don't know yet"; still open, on-site check with mains off.)*
3. Wall box type, size and free depth.
4. Distance to and type of the nearby wall socket.
5. Wi-Fi reception in the box.
6. Allowed input voltages and current limits of the dev board pins (AMS1117 current and dropout, D26 drop); MAX485-M module ratings. Not stated in raw.
7. Average Wi-Fi-connected current (not in the module datasheet).
8. Temperature limits of the Daikin parts (not found).
9. Feeding power into the 3V3 pin puts it straight onto the AMS1117 output *(inferred concern, from the schematic: no protection on J1-1/2)*.
10. ~~Hiding location (user: not decided yet).~~ **Decided 2026-12-01:** at the panel, printed surface case next to / below it (see Decisions).

**On-site / bench checks before deciding** (from the architect evaluation 2026-11-29, see Options; these refine items 2–5):

11. With mains off: are L / N / PE present in the panel box, which MCB feeds them, and is it a pass-through? (relates to D1) *(User 2026-12-01: "don't know yet"; open.)*
12. Box type, diameter, depth, free volume, plastic or metal; room for an extension box or a second box. **2026-12-01 photo:** behind the panel base window a dark cavity with an arc-shaped upper outline and coiled black cable suggests a round flush box or round hole (low-medium); type, size, depth and material not determinable; worksheet W6.11 (optional for option 4) still unmeasured ([[sources/ekwhctrl1-panel-photos-2026-11-28]], `datasheet-reader`, images read visually).
13. Distance and route to the nearest socket. *(User 2026-12-01: not determined yet; the user prefers using the 230 V in the panel wall box if possible, see User constraints.)*
14. Wi-Fi RSSI at each candidate spot with the cover closed; target better than ≈ −70 dBm (external, rule of thumb).
15. Bench: the J1-21 input test (USB unplugged, 5 V on J1-21 / GND on J1-22: PWR LED lights and 3V3 ≈ 3.3 V), and whether a USB-C-to-C charger works (CC pull-downs unknown).
16. Dimensions of the dev board and of the MAX3485 module.
17. Local rules on work in the distribution board and on SELV + mains in one box. *(2026-12-01: extended by on-site checklist item 8, Options §5.5: who may work on the fixed installation, adding a box to a circuit, RCD.)*
18. ~~**Open user decision:** does tapping the fancoil mains feed upstream of the fancoil (option c-2, junction box) count as "touching the fancoil"? The hard rule covers only "+ A B -" and CP, not the fancoil mains L/N terminals; feeding from the fancoil PCB terminals is the architect's recommendation to avoid (2026-11-29, proposal), not a user decision.~~ **Moot (2026-12-01)** by consequence: location (c) was not chosen (Decisions: location at the panel, D-P1). Not a user ruling on the question itself.
19. **Can the panel base come off without lifting any field wire?** (look only; never unland "+ A B -" / CP). Added 2026-12-01 from the architect evaluation (Options §5.1, 0.1, *inferred*). Decides whether the panel-box 230 V feed is possible at all (Decisions H1). Worksheet row W6.15 proposed (H4, pending).
20. **Which flush USB insert** (from the house's installed switch range, brand / series) and which frame; on-site checklist item 7 (Options §5.5), worksheet W6.13 (Decisions H2, H4).

**On-site checklist 2026-12-01** (architect evaluation, look and measure only): see Options §5.5; it maps to items 2 / 3 / 11 / 12 / 13 / 14 / 17 / 19 / 20 above.

## Options
**Status: architect evaluation 2026-11-29, proposal, not decided.** Relayed by the orchestrator (session 2026-11-29, not in raw). Facts from raw are cited; standards and products are *(external)*; derived values are *(inferred)*. §5 adds the architect evaluation of 2026-12-01 (wall-box 230 V); the supply architecture is decided since 2026-12-01 (Decisions H2).

### 1. Input choice
- **Preferred: 5 V into the USB-C "COM" port** (USB1, CH343 console) via D26 + AMS1117 ([[sources/yd-esp32-s3-coreboard-schematic]] SCH p2; see [[entities/yd-esp32-s3-coreboard]] Power path). This is the path already used on site (phase-1 run 2026-11-28, [[concepts/firmware-architecture]]).
- **Fallback: J1-21 "5V" pin**, needs a header adapter. Per the schematic J1-21 feeds the 5V net through D3, and the open "IN-OUT" link only stops 5 V coming *out* of the pin ([[entities/yd-esp32-s3-coreboard]] Power path). So powering via J1-21 needs **no soldering** *(inferred from the schematic diode direction)*. Bench test still needed (Gaps item 15). *(Note 2026-12-01: "no soldering" here is a property of this path, still true; the constraint behind it, "user cannot solder" (2026-11-28), is corrected to "can solder, not preferred" (user 2026-12-01), see User constraints. The preference order of §1 is unchanged.)*
  - *Clarification (not a wiki conflict):* the orchestrator's brief to the architect had wrongly said J1-21 needs "IN-OUT" closed. The wiki was already right; nothing changed on [[entities/yd-esp32-s3-coreboard]].
- **Rejected: 3.3 V into the 3V3 pin.** VDD33 must stay at 3.0–3.6 V with abs max 3.6 V ([[sources/esp32-s3-wroom-1-datasheet]] PDF p30), so there is no margin. It backfeeds the AMS1117 output (J1-1/2 unprotected, [[sources/yd-esp32-s3-coreboard-schematic]] SCH p2), and it fights a USB supply if USB is plugged in later *(inferred)*.
- **Supply size:** 5 V / ≥ 1 A, 2 A comfortable *(inferred* from ≥ 0.5 A external supply and 355 mA TX peak, [[sources/esp32-s3-wroom-1-datasheet]] PDF p30–31*)*. Prefer 5.0–5.25 V output and a short cable, because of the D26 drop + AMS1117 dropout (values not stated in raw, Gaps item 6) *(inferred)*.
- **USB-C CC:** whether the board has 5.1 kΩ CC pull-downs is unknown (open). Use a USB-A charger with an A-to-C cable unless a C-to-C charger is bench-tested (Gaps item 15) *(inferred)*.
- **Heat:** loss ≈ 1 W *(inferred)*; avoid sealing the node in with the panel's electronics.

### 2. Options table
| Opt. | What | Notes |
|---|---|---|
| A | Enclosed AC/DC module: **enclosed screw-terminal / flying-lead module (flush-box type, e.g. TRACO TIW 06) or screw-terminal module**, class II, EN 62368-1 *(external)*. *Corrected 2026-12-01 (architect evaluation 0.5, external): the original wording was "~~Enclosed AC/DC module with screw terminals, Mean Well IRM-05-5ST / IRM-10-5ST class~~"; the current IRM-10 (2025-08-08) / IRM-20 (2025-11-21) datasheets list PCB-pin models only (no "ST"); the smallest screw-terminal IRM found is IRM-30-5ST (5 V 6 A), oversized for a 60 mm box. See §5.3.* | Does not fit a 60 mm round box together with the node; needs a deep / 2-gang / junction box with a partition *(inferred)*. |
| A' | HLK-PM05 / 5M05 *(external)* | ~~**Excluded:** PCB pins mean soldering (user cannot solder, 2026-11-28); copies / certification doubtful.~~ **Corrected 2026-12-01 (user: can solder, not preferred):** soldering is **no longer a hard exclusion**, now **not preferred**. The other reason stays: **copies / certification doubtful** *(external)*. Also *(inferred)*: a bare PCB-pin module needs its own rated enclosure, an input fuse and mains / SELV separation. Not chosen; H2 (option B) unchanged. See Decisions, "HLK-5M05 question". |
| B | Flush socket insert with USB (Gira / Jung / Busch-Jaeger / Schneider / Legrand / Niko ranges, *external*) | Takes a whole box; the node goes in a second box. |
| C | Branded plug-in USB charger at the existing socket | Lowest cost and work; the hidden part is the cable route. |
| D | DIN-rail supply in the distribution board (Mean Well HDR / DDR class, *external*) | Preferably 12/24 V plus a local DC-DC to 5 V over a long run. Best separation; needs DB work. |
| E | PoE splitter with 5 V USB *(external)* | Only if Ethernet is already there. |

- **Batteries:** not viable *(inferred* from the currents above*)*.
- **Wi-Fi:** the module has a PCB antenna; avoid metal boxes and voids; keep the antenna away from mains *(inferred)*.
- **Separation:** the manual says to keep the bipolar cable separate from power supply cables ([[sources/n420384a-english]] p3). With mains + SELV in one box use a partition or reinforced insulation *(inferred, HD 60364 practice, external)*.

### 3. Ranking per location (proposal)
- **(a) Panel wall box (least preferred):** 1. C or D remote, bringing only SELV into the box; 2. A in a deep / extension box with a partition. Avoid mains + node in the panel's 60 mm box.
- **(b) Separate box nearby (recommended):** 1. A in a plastic 2-gang / deep box with a partition, output to COM; 2. B in a 2-gang frame (USB insert + node under a blank plate); 3. C with a short concealed cable.
- **(c) Near the fancoil / in a void:** 1. C if a socket exists there; 2. A in a junction box fed upstream of the fancoil, not from the fancoil PCB terminals (architect recommendation 2026-11-29, proposal, not a user decision; not in raw). Whether tapping the fancoil mains feed upstream counts as "touching the fancoil" is an open user decision (Gaps item 18). *(Annotation 2026-12-01: moot, because location (c) was not chosen (D-P1); this is not a user ruling on the question itself.)* Downsides: worst Wi-Fi; a longer RS485 run (re-check termination, see [[concepts/firmware-architecture]]); RS485 near fancoil power cables ([[sources/n420384a-english]] p3).

### 4. Risks
- **Floating GND:** with a class II supply the node GND stays floating; **never tie it to PE**. GND to "-" remains a separate decision (measure first; "-" may be shared with CP) *(inferred; see RESUME "Next" item 6 and [[concepts/firmware-architecture]])*.
- **Y-capacitor leakage** can put mains-frequency common mode on the floating node, a possible contributor to the `gap_bytes` / stray bytes at operation start *(inferred)*. Re-run the D.9x check with the final supply.
- **Service laptop:** a laptop on COM while option A/B is wired changes the ground reference; the W4 rules apply ([[concepts/firmware-architecture]]).
- **Protection:** MCB (+ RCD per local code); for A, the external fuse per the module datasheet (slow-blow, in a screw-terminal holder) *(external, datasheet not in raw)*; for D, a dedicated small MCB.
- **RS485 module stays on 3V3**; never feed it 5 V while RO goes direct to GPIO4 (OS4, [[concepts/firmware-architecture]] section 4).

### 5. Using 230 V from the panel wall box (architect evaluation 2026-12-01)
**Status: architect evaluation 2026-12-01, proposal**, relayed by the orchestrator (session 2026-12-01, not in raw). Product and standard facts are *(external)* (manufacturer pages / datasheets, not in raw, not verified by the wiki-keeper); site deductions are *(inferred)*. The user's decisions on it are under Decisions (H1–H4).

#### 5.1 Site constraints
- **0.1 Base window *(inferred* from [[sources/ekwhctrl1-panel-photos-2026-11-28]] W11.4 / W11.6 / W11.9*)*:** the field wires exit through a **single (apparently closed) window** in the base and are landed on the **front unit**; the base has **no bottom / side entry**. So any work inside the panel's wall box (tapping L / N, fitting a module, opening a knockout) **probably needs the base off**, which may need unlanding "+ A B -" / CP, **against the hard rule** (RESUME.md "Hard rules"). Site check: can the base come off without lifting any wire (look only) (Gaps item 19).
- **0.2 A/B path *(inferred)*:** without drilling the Daikin housing (modifying / tampering forbidden, [[sources/n420250a-installation-manual]] p4 §1.1), the A/B lead needs a **wall path from behind the case into the panel wall box and through the base window**, whatever supply is chosen.
- **0.3 Heat:** the panel's probable on-board sensor should be away from heat sources ([[sources/n420250a-installation-manual]] p11; "on-board sensor" is *inferred*). Put the box / case **beside** the panel rather than directly below it (heat rises, *inferred*).
- **0.4 Separation:** keep switching supplies away from the "+ A B -" cable ([[sources/n420250a-installation-manual]] p13; [[sources/n420384a-english]] p3). Loss of panel–fancoil communication for > 5 min gives a fancoil error and the unit is deactivated ([[sources/n420250a-installation-manual]] p9).

#### 5.2 Architectures
| # | Architecture | Architect verdict |
|---|---|---|
| (i) | Supply module in the panel's own wall box | **Not recommended** |
| (ii) | Deeper box / extension ring behind the panel | **Not recommended** |
| (iii) | New flush box **beside** the panel with a flush-box 5 V module behind a rated blank plate | Rank 2 |
| (iv) | Flush **USB charging insert** in a new box beside the panel | **Rank 1** |
| (v) | DIN module in a surface enclosure or in the distribution board (= option D) | Rank 3 |

Ranking: (iv), (iii), (v); (i) / (ii) not recommended. Architecture (iv) corresponds to option **B** of §2 *(inferred mapping)*.

#### 5.3 Example products *(external, not in raw)*
- **(iii) TRACO TIW 06-105:** 5 V 1.0 A, Ø ≈ 50–55 × 23.6 mm, flying leads, class II prepared, IEC/EN 62368-1, ≤ 300 mW no-load, −25…+50 °C; external 6 A slow-blow fuse recommended ("to be assessed"). <https://tracopower.com/series/tiw>, <https://www.mikrocontroller.net/attachment/708415/tiw06_datasheet.pdf>
- **(iii) ABUS TVAC35210:** 5 V 2 A, lever clamps; protection class / standards **not found**. <https://abus.com/products/TVAC35210>
- **(iv) Gira USB-Spannungsversorgung 2359 00 / 2349 00 / 2369 00:** 5 V ±5 % 3 A, class II, AC 120–240 V, ≤ 0.1 W standby, 0…+35 °C, installation by qualified electricians, needs a System 55 frame. <https://partner.gira.com/data3/23591710.pdf>
- **(iv) Jung USB15CA:** 5 V 3 A (listing only).
- **(v) Mean Well HDR-15-5:** DIN rail, 5 V 2.4 A, adjustable 4.5–5.5 V. <https://www.tme.eu/html/EN/power-supply-switching-for-din-rail-hdr-15-mean-well/ramka_19810_EN_pelny.html>
- ~~**Excluded (PCB pins = soldering; user cannot solder, 2026-11-28):**~~ **Not preferred (solder), no longer excluded on that ground alone** (correction 2026-12-01, user: can solder, not preferred; other drawbacks of bare PCB-pin modules, *inferred*: own rated enclosure, input fuse, mains / SELV separation; HLK-PM: copies / certification doubtful, §2 row A′): Mean Well IRM-10-5, IRM-20-5 (<https://www.meanwell.com/Upload/PDF/IRM-10/IRM-10-SPEC.PDF>, <https://www.meanwell.com/Upload/PDF/IRM-20/IRM-20-SPEC.PDF>), RECOM RAC05-K, HLK-PM.
- **Correction 0.5:** see §2 row A (no "ST" variant of IRM-05 / IRM-10 in the current datasheets; smallest screw-terminal IRM found = IRM-30-5ST, 5 V 6 A, oversized).

#### 5.4 Fallbacks
If there is no usable L / N in the panel box, or the base cannot come off without lifting a wire, or local rules forbid it:
- **F1:** the same insert box, fed from the **nearest socket's box**.
- **F2:** plug-in USB-A charger (option C).
- **F3:** DIN rail in the distribution board (option D).

#### 5.5 On-site checklist (look and measure only)
Mains off and checked dead; **never touch "+ A B -" / CP; pull no wire.**

| # | Check | Gaps | Worksheet |
|---|---|---|---|
| 1 | L / N / PE in the panel box, seen through the base window: colours; terminated / spare / pass-through; MCB / RCD identified by a qualified person (not by probing) | 2, 11 (D1) | W6.9 |
| 2 | Base removable without lifting any wire? | 19 | W6.15 (proposed, H4, pending); context W11.5 / W11.7 |
| 3 | Box type, diameter, depth, material, contents, offset | 3, 12 | W6.1–W6.4, W6.11 |
| 4 | Wall around the panel: free area; hidden pipes / cables along the planned chase; chase route and length | 12 | W6.12, W6.14 (no row for hidden pipes / cables) |
| 5 | Nearest socket: distance, route, and whether its box could feed a new box (F1) | 4, 13 | W6.7 |
| 6 | RSSI at the case spot (target better than −70 dBm) | 5, 14 | W6.8 |
| 7 | Installed switch range (brand / series) for the insert and frame | 20 | W6.13 |
| 8 | Local rules: who may work on the fixed installation, adding a box to a circuit, RCD | 17 | W6.10 |

Worksheet row IDs checked against `docs/hardware/measurement-worksheet.md` *(local inspection 2026-12-01)*; ~~W6.15 does not exist yet.~~ W6.15 added later 2026-12-01 (H4 done, see Decisions).

## Decisions
- **Location (user, 2026-12-01; AskUserQuestion, relayed by the orchestrator, not in raw):** the node sits **at the EKWHCTRL1 panel, in a 3D-printed surface case next to / below the panel** = option 4 of the architect's enclosure placement evaluation of 2026-12-01 ([[concepts/productization]] E, D-P1). This corresponds to location (a) "at the panel" in Options §3 but **outside** the panel's wall box (surface-mounted) *(inferred mapping)*. No thermal pre-test (D-P2).
- ~~**Supply option: still undecided**~~ *(superseded 2026-12-01 by H2 below)* (Options §2 A–E; the Options §3 ranking for location (a) suggests bringing only SELV to the panel, e.g. C or D remote, architect proposal 2026-11-29). Mains is never inside the printed case ([[concepts/productization]] E).
  - **User preference 2026-12-01 (AskUserQuestion, relayed by the orchestrator, not in raw):** option **A**, using 230 V from the panel wall box if present (not a decision; mains in the wall box is unverified, D1 open). *(Superseded by H2.)*
  - ~~**Architect evaluation of fitting supplies requested 2026-12-01 (pending)**~~ **Done 2026-12-01:** Options §5.

### User decisions H1–H4 (user, 2026-12-01, AskUserQuestion; relayed by the orchestrator, not in raw)
- **H1 Hard rule kept:** if the panel base can only come off by unlanding "+ A B -" / CP, the panel-box 230 V feed is **dropped** (fallbacks F1–F3, Options §5.4); **no exception**.
- **H2 Supply architecture = (iv):** a flush **USB charging insert** (installation-rated, from the house's switch range) in a **NEW flush box beside the panel**, never in the panel's own wall box; a short **USB-A-to-C** cable to the node's COM port (USB-A because the board's CC pull-downs are unknown, Options §1). **Product not chosen** (W6.13 / switch range, Gaps item 20). **Feed source** decided after the site checks: from the panel wall box only if L / N is present and usable **and** the base comes off without lifting any wire **and** local rules allow; otherwise **F1** (from the nearest socket's box). Note: this is **option B** in §2 terms; the user had leaned to A *(inferred mapping)*.
- **H3 A/B path:** its own path (own hole / conduit from behind the case into the panel wall box, then through the base window); **never through a box containing mains**.
- **H4 Worksheet:** add **W6.15** "base removable without lifting any field wire (look only): yes / no / unknown"; re-label W6.11 / W6.13 / W6.14 as "required if the supply uses a wall box". The architect amends 026, `product-dev` edits the worksheet. State *(local inspection 2026-12-01)*: `tasks/026-hardware-bom-wiring.md` "Amendment 2026-12-01 (2): hw-power rows (user H1-H4)" is written (uncommitted); ~~the worksheet edit is **pending** (no W6.15 yet; W6.11 / W6.13 / W6.14 still marked optional).~~ **Done 2026-12-01:** worksheet edited by `product-dev`, orchestrator-verified (W6.15 present once; W6.11 / W6.13 / W6.14 re-labelled "Required if the supply uses a wall box"; 4 lines removed / 8 added; uncommitted); W6.15 confirmed present by local inspection.
- **Still open:** placement beside vs below (architect recommends beside at the same height, Options §5.1 0.3; D-P1 allows beside / below; not decided); protection (MCB / RCD per local rules, W6.9); voltage margin at the 4.75 V worst case of a 5 V ±5 % insert (bench test, Gaps items 6 / 15); D1.
- Consumers: [[concepts/productization]] (BOM, installer guide; 027 power entry stays the default USB-C COM, D-P5 unchanged).

### Soldering correction and HLK-5M05 question (2026-12-01)
- **User correction (chat 2026-12-01, relayed by the orchestrator, not in raw):** "One correction. I can do soldering. Just not preferred, but it is possible." Replaces the 2026-11-28 statement "user cannot solder" (kept, struck, under User constraints and on [[entities/yd-esp32-s3-coreboard]]). Effect: soldering-based exclusions (§2 row A′, §5.3 list) become "not preferred". **No decision changed:** H1–H4 and D-P1..D-P5 stand.
- **User question 2026-12-01 (relayed by the orchestrator, not in raw):** Hestore item 100.449.95 = **Hi-Link HLK-5M05**: 5 V DC 1 A 5 W, 100–240 V AC input, THT, short-circuit + overcurrent protection *(external: shop page <https://www.hestore.hu/prod_10044995.html>, per the orchestrator; datasheet not read, not verified by the wiki-keeper)*.
- **Orchestrator answer (2026-12-01, not in raw):** electrically 5 V 1 A meets the ≥ 1 A sizing (Options §1); output tolerance unknown (relevant to the 5 V margin, Gaps items 6 / 15); same category as row A′ (bare PCB-pin module: own rated enclosure, input fuse, mains / SELV separation *(inferred)*; copies / certification doubtful); **not a fit for H2** (rated flush USB insert). No decision changed.
- Note *(inferred)*: N420250A p11 says to install the panel away from heat sources (no distance given); the ≈ 1 W node beside the panel is relevant to how close the case may sit (Facts above).
