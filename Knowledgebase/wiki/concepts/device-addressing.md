---
title: Device addressing
type: concept
sources: ["EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf", "EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf", "phase1-probe-2026-11-28-b-read-image.log", "phase1-probe-2026-11-28-measurement-log.md", "Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf", "EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf"]
updated: 2026-12-01
---

# Device addressing

- Address range 1–255, default 1, held in register 200 (ADR, R/W) — [[concepts/register-map]].
- Keypad procedure (p6): panel in standby → hold AUTO 5 s → "001" flashes → set 1–255 with the **[+] / [—]** keys (as drawn in the manual; an earlier wiki version said "up/down") → confirm with the standby key or wait 10 s (`datasheet-reader`, pages rendered as images, 2026-11-08).
- Reg 200 ADR range 1..255, default 1 (p4, note 1).
- Recommendation: keep a table of addresses/locations; p7: "Do not assign any fancoil to 001 ... Address 001 – Leave free!" (for future replacements/additions).
- **Which port:** only one address is documented; the manual does not say which port (EKWHCTRL1 "A A B B -" or the fancoil link) it applies to *(inferred: the panel's slave address on "A A B B -")*. Note the tension: default is 1, yet p7 says leave 001 free (recorded as printed). Phase-1 test: does the panel answer at its reg-200 address on "A A B B -"? ([[concepts/bus-topology]] item 1).
- **This installation (user-reported, on site 2026-11-28, checklist C.5, [[sources/phase1-probe-2026-11-28-measurement-log]] line 126):** address read on the [[entities/ekwhctrl1]] panel with the keypad procedure above (standby, hold AUTO 5 s): **01**. Matches the phase-1 image address (`addr=1`), so no `mb addr` change is needed ([[concepts/firmware-architecture]] section 7). ~~Whether the panel answers at 01 on "A A B B -" is still to be shown (D.2+).~~ **Confirmed by bus reply 2026-11-28 (D.1 result / D.2, [[sources/phase1-probe-2026-11-28-b]]; reg 200 read `0001` in the D.3 sweep, line 264):** the panel answers FC03 at address 1 on "A A B B -". So the keypad / reg-200 address is the slave address on this port (fact for this installation; the manual still does not say so).
- **2026-12-01 (captured: [[sources/ekwhctrl-modbus-quick-reference-r03]], [[sources/n420250a-installation-manual]]):** the quick reference names reg 200 ADR "Modbus slave address" (EKWHCTRL1, p7; "Modbus address" for EKWHCTRL0, p4), min 1, max 255, default 1, R/W, "The change is immediately effective." (p5, p8), and lists "Modbus Address: 1" for the panel's "PC port" (p6). This backs the "which port" inference above with a source (port = "A A B B -" via the "PC" label in N420250A p12, *label match, inferred, high*).
- **Conflict C8 – address / setup procedure (recorded; not necessarily a contradiction):** N420384A p6: standby → hold AUTO 5 s → "001" flashes (above; used on site, C.5). N420250A p16: setup menu "from display off", press "ON" 10 s until "Ad", item "Ad Reserved ("01" default)". That "Ad" is the address is *(inferred)* only; N420250A calls it "Reserved". Both may be different menus or firmware generations *(inferred)*. The on-site reading 01 came from the N420384A procedure.
- Applies to [[entities/ekrtctrl1]] and [[entities/ekwhctrl1]] (also EDB649 / ESD659 kits per manual). Link: [[concepts/modbus-rs485-link]].
