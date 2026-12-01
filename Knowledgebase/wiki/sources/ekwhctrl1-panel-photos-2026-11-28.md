---
title: Photos of the opened EKWHCTRL1 panel and its base plate (user, 2026-11-28)
type: source
sources: ["20261128_184923.jpg", "20261128_185009.jpg"]
updated: 2026-12-01
---

# Photos of the opened EKWHCTRL1 panel (2026-11-28)

Raw: `20261128_184923.jpg` (photo 1) and `20261128_185009.jpg` (photo 2), user photos of this installation's [[entities/ekwhctrl1]]. User statement (2026-12-01, relayed by the orchestrator): "pictures about the disassembled wall panel together with its mounting bracket and there is a measuring tape on one of the pictures to show the size of the wall mounting bracket".

**How it was read:** `datasheet-reader`, 2026-12-01, both images **read visually** (EXIF read from the files). The wiki-keeper also viewed both images (2026-12-01) and found them consistent with the report; no reading below comes from the wiki-keeper alone. Confidence markers are kept as reported (high / medium / low). Photo-derived numbers are "read from photo, ± tolerance" or "scaled estimate, low confidence"; they are **not** measurements and do **not** fill `docs/hardware/measurement-worksheet.md` (the user fills it; [[concepts/productization]] E).

## File facts (EXIF)
- Both: camera samsung "Galaxy S26 Ultra".
- Photo 1: DateTimeOriginal 2026:11:28 18:49:23, 2624 x 1968.
- Photo 2: DateTimeOriginal 2026:11:28 18:50:09, orientation 6, shown as 1884 x 2512.
- No focal-length tags; the files are possibly exported / resized *(inferred)*.
- Related older photo: `20261107_192127.jpg` (blue RS485 breakout on a breadboard, red/white twisted pair landed on its green screw terminal) is **already captured** as [[sources/max485-module-photo]]. Its red/white pair has the same colours as the pair in these photos; same lead *(inferred, medium)*.

## What is shown (high confidence unless marked)
- The white **base plate** is still screwed to the wall, inside facing the camera; the front unit is removed.
- Photo 1 (from below, foreshortened): the rear of the **front unit**: green PCB, green terminal strip, two 4-pin headers, a daughterboard. Photo 2: roughly straight on; front-unit edge at the bottom right; a tape measure across the top of the base.
- **Field wires:** four black wires come out of the base cable window and are landed on the terminal strip on the front unit. A **red/white twisted pair** is landed on the same strip at the opposite end.
- **Wall cavity:** behind the window a dark cavity with an arc-shaped upper outline and coiled black cable; suggests a round flush box or round hole (low-medium). No marking, size or depth determinable.

## Tape reading (photo 2)
- Stanley "5m" tape, metric; hook (zero) at the right, **not hooked** on the bracket.
- Readings at the outer edges of the base front rim: right ≈ 0.25 cm, left ≈ 10.3 cm (± 1 mm each).
- **Base width (read from photo) ≈ 100 mm ± 3 mm.** Quick check only, not a measurement: hook slack, stand-off from the wall, parallax; the front rim is not necessarily the footprint.
- Base height: **not spanned** by the tape; scaled estimate ≈ 55–60 mm (low confidence, pixel ratio, perspective ignored).
- Front-unit size and base depth: not determinable.

## Housing details vs worksheet rows (W-IDs from `docs/hardware/measurement-worksheet.md`, local inspection)
- **W11.2 (base outline):** width ≈ 100 ± 3 mm (read from photo); height scaled estimate only; thickness not determinable.
- **W11.3 fixing (high):** two countersunk Pozi / Phillips screws, left and right at mid-height, in opposing slots (left slot horizontal, yellow-zinc screw; right slot vertical, bronze screw). Unused: two vertical slots left of centre (the left one has cracked / torn plastic, photo 2), one long horizontal slot right of centre, one diagonal slot lower left, ≈ 3–4 circular outlines (possible knockouts, *inferred*). **Agrees** with [[sources/n420250a-installation-manual]] p11 (base fixed with two screws through opposing holes).
- **W11.4 cable window (high):** one rectangular window at the top centre of the base, touching the top inner wall, wider than tall; scaled estimate ≈ 40 x 14 mm, centred ≈ 50 mm from the left edge (low). The black wires exit at its lower right corner.
- **W11.5 engagement:** the bottom rim has an angled / triangular catch with a rectangular slot (bottom left), rectangular slots / tabs (bottom right), small tabs below the bottom rim; a small notch at the top edge of the window. Probably the receivers for the manual's "two protruding teeth" (N420250A p11) *(inferred, low-medium)*. Opening direction not determinable.
- **W11.6 terminal strip (high):** on the PCB on the rear of the **front unit**, not on the base. This **confirms by photo** the earlier wiki inference "(inferred, medium)" from N420250A p12. 10 screw positions (medium-high), matching the manual's 10-way strip. In photo 1 the black wires sit on the 4 right-hand positions (7–10); white at position 1 or 2, red at 4 or 5 (low). Silk "PC" legible beside the left group (upside down in the photo); "FAN COIL" not legible. Mapping *(inferred, low-medium)*: with the board rotated 180° in the photo, the right 4 = "+ A B -" (FAN COIL, the 4 black field wires) and the left group = "- B B A A [contact]", so the red/white pair is on the **PC** ("A A B B -") port; if white is at position 1 it would be on "-", not on B. **Check by eye only.** Tallest rear-part candidates: the two 4-pin headers, the daughterboard, the terminal strip, a black component marked "Ω01M." (as seen); heights not determinable. Block X / Y not determinable.
- **W11.7 slack (low, photo observation only):** black wires in loose curves, no visible tension, the front ≈ one base-height below the base; more cable coiled in the cavity; the front could move ≈ 8–10 cm without tension (estimate).
- **W11.8 vents / metal:** base top wall: two groups of ≈ 5–6 slots; base bottom wall: a left group of 5 slots, a right group in photo 1. Visible metal: screws, header pins, a silver metal part beside the terminal strip on the front unit (shield or bracket, unknown). Front-face vents not visible.
- **W11.9 entries:** circular knockout-like outlines on the base floor (not opened); **no bottom or side cable entry visible on the base edges**; the only used entry is the rear window. Front-shell bottom notch: not visible.
- **W6.11 (wall box):** round box or hole suggested (low-medium); type / size / depth not determinable.
- **Not determinable:** W11.1, base height / depth, exact W11.4, W11.5 engagement + opening direction, W11.6 X / Y + per-position labels + tallest-part height, front-shell vents, W11.9 front-shell entry, W6.11 type / size. **W6.12 not shown.**

## Legible text
Upside-down PCB sticker, partly covered: "Rev.2.4", "…740A299" (first character hidden), "…422", "CE", "UK CA" mark; brand fragment unreadable. Silk "PC". Fragments "V X O D" (possibly upside-down "A A B B", low). "RS41…" truncated near the daughterboard pins. "Ω01M." on a black part. **No Daikin model number visible**, so the identity as EKWHCTRL1 rests on the user statement and the site context *(inferred)*.

## State of the A / B pair at photo time (history; current state answered 2026-12-01)
- The photos (18:49–18:50, 2026-11-28) show the red/white pair **still landed** on the panel strip (on the PC side, *inferred*).
- [[sources/phase1-probe-2026-11-28-measurement-log]] D11 row (raw line 134) records after the run (monitor closed 14:46:49) "A/B disconnected" and "Photo after disconnect: not confirmed"; C1.photo (raw line 115) says both blocks were photographed, file names not recorded. **No earlier record is changed.**
- Possible reading: these may be the C.1 or post-disconnect photos *(inferred, unconfirmed)*; C.1 was before wiring, so a landed pair suggests after the run; then "A/B disconnected" probably meant the node end *(inferred)*.
- **Current state (user-reported 2026-12-01, AskUserQuestion via the orchestrator, not in raw):** the red/white pair has since been **removed from the panel**; nothing of the node is landed on the panel today, and "nothing is connected to A A B B -" holds again. The photo-vs-D11 mismatch above stays recorded as history.
- **Historically open, no longer safety-relevant:** which exact terminals red / white used on 2026-11-28 (photo reading low confidence, see W11.6 above). Recorded on [[entities/ekwhctrl1]] (f) and [[concepts/bus-topology]].

## Used on
[[entities/ekwhctrl1]] (housing, terminal strip on the front unit, A / B state question), [[concepts/productization]] E (worksheet context), [[concepts/node-power-supply]] (Gap 12 / W6.11), [[concepts/bus-topology]] (A / B state after the run), [[sources/n420250a-installation-manual]] (photo confirmation of p11 / p12 points).
