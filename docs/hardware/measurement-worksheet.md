# Measurement worksheet (for the user)

Audience: the person who owns the parts (the user). Purpose: collect every measurement the enclosure (task 027) and the final hardware docs (task 026 final pass) need. Status 2026-12-01: blank. Fill it in, then send it (or a photo of a printout) to the orchestrator; `wiki-keeper` records the values as user measurements before the final pass (H4).

## How to measure
1. **Unpowered.** USB unplugged, nothing wired to the panel. For W6 (location) mains is off whenever you open a box, and you **never touch "+ A B -" or CP** (hard rule).
2. Use a calliper if you have one, otherwise a ruler. Unit mm, one decimal if you can. Write `n/a` if not applicable, never guess.
3. Reference corner for a board or module: the **USB-C end** of the board, **top side up** (the side with the module / chip). X runs along the long edge from that end, Y across the short edge from the corner on your left, Z up from the PCB's bottom face. For a module, use its own logic header end as the reference and say which in the `value` cell.
4. One photo per row, with the ruler in view. Put the file name in the last column.
5. Anything you cannot measure: write `not measured` and the reason.

Consumers: **027 req N** = the numbered requirement in `tasks/027-enclosure.md`; the exact parameter name is `TBD (027)` (the enclosure spec does not name them yet). **BOM** = row in [BOM.md](BOM.md) section 5. **wiring** = [wiring.md](wiring.md).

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

## TBD list
- All value cells above: TBD (user).
- W3, W4: TBD (MAX3485 choice, breakout choice).
- W5, W6: TBD (hw-power decision).
- W7: TBD (task 024 label size).
- 027 parameter names: TBD (027).
- W9, W10 are additions to the spec's W1 - W8; the orchestrator confirms they stay.
