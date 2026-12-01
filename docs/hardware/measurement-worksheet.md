# Measurement worksheet (for the user)

Audience: the person who owns the parts (the user). Purpose: collect every measurement the enclosure (task 027) and the final hardware docs (task 026 final pass) need. Status 2026-12-01: blank. Fill it in, then send it (or a photo of a printout) to the orchestrator; `wiki-keeper` records the values as user measurements before the final pass (H4).

## How to measure
1. **Unpowered.** USB unplugged, nothing wired to the panel. For W6 (location) mains is off whenever you open a box, and you **never touch "+ A B -" or CP** (hard rule).
2. Use a calliper if you have one, otherwise a ruler. Unit mm, one decimal if you can. Write `n/a` if not applicable, never guess.
3. Reference corner for a board or module: the **USB-C end** of the board, **top side up** (the side with the module / chip). X runs along the long edge from that end, Y across the short edge from the corner on your left, Z up from the PCB's bottom face. For a module, use its own logic header end as the reference and say which in the `value` cell.
4. One photo per row, with the ruler in view. Put the file name in the last column.
5. Anything you cannot measure: write `not measured` and the reason.

Consumers: **027 req N** = the numbered requirement in `tasks/027-enclosure.md`; the exact parameter name is `TBD (027)` (the enclosure spec does not name them yet). **BOM** = row in [BOM.md](BOM.md) section 5. **wiring** = [wiring.md](wiring.md).

Also: **installer guide** = [docs/installer-guide.md](../installer-guide.md) (task 025). **hw-power** = the hw-power track, [node-power-supply](../../Knowledgebase/wiki/concepts/node-power-supply.md). **027 scope check** = only needed if the placement option changes from option 4 (user D-P1, 2026-12-01).

## W1. YD board (ESP32-S3 N16R8, printed "ESP32-S3-N16R8")

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W1.1 | PCB length | long edge, USB-C end to antenna end | mm | | | 027 req 1 (seat), 2 |
| W1.2 | PCB width | short edge | mm | | | 027 req 1 |
| W1.3 | PCB thickness | calliper on a bare edge | mm | | | 027 req 1 |
| W1.4 | Height of the tallest top part | from the PCB top face; name the part | mm | | | 027 req 1 (lid clearance) |
| W1.5 | Height of the bottom parts / pins | from the PCB bottom face; say if header pins are fitted and how far they protrude | mm | | | 027 req 1 (standoffs) |
| W1.6 | Mounting holes: count | | n | | | 027 req 1 |
| W1.7 | Mounting holes: diameter | each | mm | | | 027 req 1 |
| W1.8 | Mounting holes: centre positions | X, Y from the reference corner, each | mm | | | 027 req 1 |
| W1.9 | USB-C "COM": position and opening | centre X, Y; width x height of the opening; height above the PCB | mm | | | 027 req 7 (cable entry), 1 |
| W1.10 | USB-C "USB": position and opening | as W1.9 | mm | | | 027 req 7 (decide if it needs an entry), 1 |
| W1.11 | BOOT button | centre X, Y; height of the cap above the PCB | mm | | | 027 req 5 (pin-hole) |
| W1.12 | RST button | centre X, Y (no hole planned, E3) | mm | | | 027 req 5 |
| W1.13 | PWR LED (red) | centre X, Y; height | mm | | | 027 req 6 (LED window) |
| W1.14 | RGB LED (WS2812) | centre X, Y; height | mm | | | 027 req 6 |
| W1.15 | Antenna end | which end; length of the PCB-antenna area measured on the module (end of the board to the metal shield) | mm | | | 027 req 2 (antenna at a wall) |
| W1.16 | Headers J1 / J2: pitch | centre to centre of two pins | mm | | | 027 req 1; wiring (breakout fit) |
| W1.17 | Headers J1 / J2: length and position | length of each header; distance from the long edges | mm | | | wiring (breakout fit), 027 req 1 |
| W1.18 | Identity check | the text printed on the PCB; "IN-OUT" bridge empty (yes / no) | text | | | board page (identity), wiring |

## W2. MAX485-M module

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W2.1 | PCB length | | mm | | | 027 req 1 |
| W2.2 | PCB width | | mm | | | 027 req 1 |
| W2.3 | PCB thickness | | mm | | | 027 req 1 |
| W2.4 | Height of the tallest top part (screw terminal?) | from the PCB top face | mm | | | 027 req 1 |
| W2.5 | Height of the bottom parts / pins | | mm | | | 027 req 1 |
| W2.6 | Mounting holes: count, diameter, centre positions | as W1.6 - W1.8 | mm | | | 027 req 1 (or clip method) |
| W2.7 | Screw-terminal position | centre X, Y; wire entry direction | mm | | | 027 req 7 (bus lead path), wiring |
| W2.8 | Logic-header position and pitch | centre X, Y of pin 1; pitch; pin names in order | mm | | | wiring (header order, TBD in wiring.md), 027 req 1 |
| W2.9 | Which header carries VCC and GND | read the silkscreen; list the pin names | text | | | wiring (module pin table) |
| W2.10 | Bus-side header | pin names in order (wiki: only "GND" readable) | text | | | wiring |

## W3. MAX3485 module (only when you have chosen one)

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W3.1 | Product name / marking | text, link or photo of the chip marking | text | | | BOM 5.2, [max3485 page](../../hardware/rs485/max3485.md) |
| W3.2 | Outline, holes, headers, terminal | the same set as W2.1 - W2.10 | mm | | | 027 req 1, 7; wiring |
| W3.3 | Arrival tests | do the list in [max3485.md](../../hardware/rs485/max3485.md) "Arrival tests" and record each reading there (link, not a copy) | V / ohm | | | BOM 5.2, wiring (termination, polarity) |

## W4. Screw-terminal breakout (only when you have chosen one)

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W4.1 | Product name | text or link | text | | | BOM row "breakout" |
| W4.2 | Outline | length x width x height with the board seated | mm | | | 027 req 1 |
| W4.3 | Board holes / mounting | count, diameter, centre positions | mm | | | 027 req 1 |
| W4.4 | Board fit | does the board seat in it with the pins aligned (yes / no) and does it block COM / USB / BOOT (yes / no) | yes / no | | | BOM, wiring section 4 |

## W5. Power supply (only after the hw-power decision)

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W5.1 | Product name and output (as printed) | text | text | | | BOM row "power supply" |
| W5.2 | Outline | length x width x height | mm | | | 027 req 7, 8 (if inside the node case) |
| W5.3 | Terminals | type, position, count | text | | | wiring section 5 |
| W5.4 | Mass | kitchen scale | g | | | 027 (mounting) |

## W6. Location (hw-power gaps; link, not a copy: [node-power-supply Gaps 11-14, 16](../../Knowledgebase/wiki/concepts/node-power-supply.md))

Mains off whenever you open a box. Never touch "+ A B -" or CP. Measure only the box and the route, not the panel's electronics.

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W6.1 | Box type, material | text; plastic or metal | text | | | hw-power; 027 scope check |
| W6.2 | Box diameter (or width x height) | inside | mm | | | 027 scope check (Gap 12) |
| W6.3 | Box depth | inside, to the wall | mm | | | 027 scope check (Gap 12) |
| W6.4 | Free volume | box minus what is already in it; or "n/a" | mm | | | 027 scope check (Gap 12) |
| W6.5 | Distance to the panel's "A A B B -" block | along the cable route | mm | | | BOM "bus cable", W8 |
| W6.6 | Cable route | text or sketch photo | text | | | BOM "bus cable" |
| W6.7 | Distance and route to the nearest socket | along the route | mm | | | hw-power (Gap 13) |
| W6.8 | RSSI at the spot, cover closed | phone method of 022 S.1; target better than about -70 dBm (*external* rule of thumb) | dBm | | | 027 P8, hw-power (Gap 14) |
| W6.9 | Mains L / N / PE present in the box, which breaker, pass-through (record only; mains off, a qualified person checks) | yes / no per item | text | | | hw-power (Gap 11), D1 conflict |
| W6.10 | Local rules on work in the distribution board, SELV + mains in one box | text | text | | | hw-power (Gap 17) |
| W6.11 | **Required if the supply uses a wall box.** Wall box behind the panel, and its offset | mains off; look only, from the side or with the panel front off (see W11 rules); box present (yes / no), type, inside diameter (or width x height) and depth; centre offset X, Y from the W11 reference corner | mm / text | | | hw-power (Gap 12); 027 scope check (options 3/5) |
| W6.12 | **Required (option 4).** Free wall area and clearances around the panel | from each panel edge (left, right, above, below) to the nearest obstacle (door frame, other device, floor, furniture, pipe); name the obstacle; wall surface material | mm / text | | | installer guide (node case placement); 027 req 2 (antenna at a wall, away from metal), req 7 (cable entry side) |
| W6.13 | **Required if the supply uses a wall box.** Chosen flush box product, and the USB charging insert + frame from the house's switch range | product name or link, inside diameter (or width x height) and depth, as printed | text / mm | | | BOM; hw-power; 027 scope check (options 3/5) |
| W6.14 | **Required if the supply uses a wall box.** Chase route from the new box to the panel's cable window | route sketch or photo; length along the route to the W11.4 window | mm / text | | | BOM "bus cable"; installer guide (options 3/5) |
| W6.15 | **Required if the supply uses a wall box.** Base removable without lifting any field wire (look only) | mains off; the node unpowered; front off only as the W11 rules allow (rules 1-4); **look only**: never touch "+ A B -" or CP, do not loosen any screw of the base, never lift, pull or unland a wire; judge from what you see whether the panel base could come off the wall with every field wire still landed; if you cannot tell without touching, write `unknown`; photo of the base and its wires | yes / no / unknown | | | hw-power (H1: feed source; "no" rules out the feed from the panel's wall box); installer guide |

## W7. Label sticker

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W7.1 | Printed label size | width x height of the printed label from task 024 (wiki: recess at least 25 x 25 mm) | mm | | | 027 req 4 (label recess) |

## W8. Bus cable

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W8.1 | Type | printed on the jacket, or text | text | | | BOM "bus cable", wiring |
| W8.2 | Length | node to panel | mm | | | BOM, wiring |
| W8.3 | Twisted pair (yes / no) | | yes / no | | | BOM, wiring |
| W8.4 | Shield (yes / no) | | yes / no | | | BOM, wiring |
| W8.5 | Outer diameter and wire cross-section | | mm | | | 027 req 7 (strain relief), wiring |

## W9. Pluggable 2-pole A / B terminal (added; not in the spec's W1 - W8)

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W9.1 | Product name | text or link | text | | | BOM row "pluggable terminal" |
| W9.2 | Outline of the fixed part (header) | length x width x height; pitch | mm | | | 027 req 7 (wall opening) |
| W9.3 | Outline of the plug part, mated | length x width x height | mm | | | 027 req 7, 9 (lid must not need the terminal pulled) |

## W10. Cable plugs and lid screws (added; not in the spec's W1 - W8)

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W10.1 | USB-C plug (or the decided power plug): body and overmould | width x height x length of the part that enters the case | mm | | | 027 req 7 |
| W10.2 | Lid screw size | thread and length of the screws in your stock (E3) | mm | | | 027 req 9 |

## W11. EKWHCTRL1 panel housing (placement option 4; added 2026-12-01, user D-P3)

> **Safety first. Read all of this before you start.**
> 1. **Mains off** before you open or take the front off the panel. The node is **unpowered** (USB unplugged, nothing wired to the panel).
> 2. **Measure the housing only**: outlines, holes, openings, positions. Do not measure, probe or test anything electrical.
> 3. **Never touch "+ A B -" or CP** (hard rule). Do not loosen any terminal screw.
> 4. **Do not pull, disconnect or extend any wire.** If the front unit does not come free without tension on a wire, do not separate it: write `not measured (front not opened)` for the rows that need it.
> 5. **W11.7 is by observation and photo only.** Do not move the front to find out how far the wires reach.
> 6. Reference: stand facing the panel as mounted. Reference corner = the **lower-left corner** of the part being measured (front unit, or base plate). X runs right, Y runs up, Z out from the wall. Unit mm, one decimal if you can; `n/a` if not applicable, never guess.
> 7. Rows marked **optional (kept for options 3/5, not needed for option 4)** may be left as `not measured`.

| ID | What | How to measure | Unit | Value | Photo file | Consumer |
|---|---|---|---|---|---|---|
| W11.1 | **Required (option 4).** Front unit outline | front on, as mounted: width x height, and depth (how far it stands out from the wall) | mm | | | installer guide (node case placement next to / below the panel); 027 req 7 (cable entry side); W6.12 |
| W11.2 | **Optional (kept for options 3/5, not needed for option 4).** Base plate outline and thickness | only if the front came off without tension on any wire (rule 4): width x height; thickness of the plate | mm | | | 027 scope check (options 3/5) |
| W11.3 | **Optional (kept for options 3/5, not needed for option 4).** Base fixing holes | count; diameter; centre X, Y of each from the base reference corner; screw type if visible | mm / n | | | 027 scope check (options 3/5); installer guide (options 3/5) |
| W11.4 | **Required (option 4).** Base cable window | the opening in the base where the field wires come out of the wall: centre X, Y from the base reference corner; width x height | mm | | | installer guide (bus pair route into the panel); BOM "bus cable"; W6.14 |
| W11.5 | **Required (option 4).** Front-to-base engagement | how the front holds on the base (hooks, snap, screw), where (X, Y of each), and in which direction it opens; look and photo, do not force | text / mm | | | installer guide (opening the panel to land A / B); 027 scope check (options 3/5) |
| W11.6 | **Required (option 4).** Terminal block position on the rear of the front unit, and the tallest rear part | centre X, Y of the "A A B B -" block from the front reference corner (look, do not touch); which side its wire entries face; height of the tallest part on the rear face, named | mm / text | | | installer guide (landing A / B, lead length); BOM "bus cable"; 027 scope check (options 3/5, tallest rear part) |
| W11.7 | **Required (option 4).** Free field-wire slack | **by observation / photo only** (rule 5): estimate how far the front could move away from the base before any wire is tight; say "estimate" | mm (estimate) / text | | | installer guide (handling the front while landing A / B) |
| W11.8 | **Required (option 4).** Vents / slots, and metal | position and size of every vent or slot in the housing (front and sides); any visible metal part (plate, bracket, frame) and its position | mm / text | | | 027 req 2 (antenna away from metal), req 3 (vents); installer guide (node case must not cover the panel's vents) |
| W11.9 | **Required (option 4).** Existing knockout, bottom or side cable entry | present (yes / no); position X, Y and size of each; already used (yes / no) | yes / no + mm | | | installer guide (bus pair entry from the surface case); 027 req 7 (cable exit side); BOM "bus cable" |

## TBD list
- All value cells above: TBD (user).
- W3, W4: TBD (MAX3485 choice, breakout choice).
- W5, W6: TBD (hw-power decision).
- W7: TBD (task 024 label size).
- 027 parameter names: TBD (027).
- W9, W10 are additions to the spec's W1 - W8; the orchestrator confirms they stay.
- W6.11-W6.14, W11.1-W11.9: TBD (user). Added 2026-12-01 by the 026 amendment (user D-P1..D-P3).
- Required for placement option 4: W6.12, W11.1, W11.4, W11.5, W11.6, W11.7, W11.8, W11.9.
- Optional (kept for options 3/5, not needed for option 4): W11.2, W11.3. These may stay `not measured`.
- W6.12 and W11 depend on the placement decision (D-P1, option 4), not on the hw-power decision.
- Panel values from the Daikin installation manual N420250A-06: TBD (capture of that raw file; not used until it is in the wiki).
- W6.15: TBD (user). Added 2026-12-01 by the 026 amendment (2) (user H4).
- Required if the supply uses a wall box: W6.11, W6.13, W6.14, W6.15 (user H4, 2026-12-01). The approved supply (user H2, flush USB charging insert in a new flush box beside the panel) uses a wall box, so these are required while H2 stands.
- Feed source of the new flush box (the panel's wall box or the nearest socket's box): TBD (hw-power, after W6.11, W6.15 and W6.7; user H1/H2).
