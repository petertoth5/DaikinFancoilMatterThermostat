---
title: N420250A-06 installation manual (heat pump convector options, EKWHCTRL0 / EKWHCTRL1)
type: source
sources: ["EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf", "20261128_184923.jpg", "20261128_185009.jpg"]
updated: 2026-12-01
---

# N420250A-06 – Installation manual, Daikin Altherma heat pump convector options

Raw file: `EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf` (28 pages; added to raw by the user 2026-12-01). Doc "A" in the 2026-12-01 capture.

**How it was read:** `datasheet-reader`, 2026-12-01, **all pages rendered and read as images** (p12 strip at 400 dpi); PDF page = printed page. A text-layer check (`pdftotext`) by the wiki-keeper only confirmed page count and a few quotes. Everything below is from that report unless marked *(inferred)*.

## Identity
- Cover p1: "INSTALLATION MANUAL", "Daikin Altherma heat pump convector options"; models EKRTCTRL1, EKRTCTRL2, EKWHCTRL0, EKWHCTRL1, EKPCBO, EKPCB4S, EKPCB10.
- p28: "cod.N420250A - 06", "Copyright 2019 Daikin", Daikin Europe N.V., Oostende.
- EKWHCTRL1 = chapter 4, pp11–13; setup menu pp16–18 "SETUP MENU FOR EKRTCTRL1 - EKWHCTRL1 - EKRTCTRL2".
- **Same product as the EKWHCTRL1 of [[sources/n420384a-english]]** *(inferred, high)*: same blocks "+ A B -" and "[contact] A A B B -" (p12, p13), same fancoil PCB drawing N540022B (pp9, 10, 13). Not stated explicitly.
- The word **"Modbus" does not appear** in this manual.
- **Probable printing error** *(inferred)*: p9 §3.1 twice says "wall-mounted remote control EKWHCTRL0" where the context implies EKWHCTRL1.

## Safety (p4 §1.1)
- "It is forbidden to modify the safety or adjustment devices without authorisation from and indications of the manufacturer."
- "Do not modify or tamper with the appliance as this could create dangerous situations and the manufacturer will not be liable for any damage caused."
- "This manual is designed only for the qualified and authorised installation technician".

## EKWHCTRL0 (pp9–10) → [[entities/ekwhctrl0]], [[entities/inn-fr-b32]]
- p9: "A remote control can be connected to a maximum of 30 fan coils that will be controlled in broadcast mode (simultaneous commands to all fan coils)."
- p9 error table: "Communication error. The circuit board expects continuous information exchange on the serial line with the wall-mounted control EKWHCTRL1. If this exchange is lost for more than 5 minutes, an error warning is displayed and the unit deactivated." → "6 flashes + pause".
- p10: "-AB+ serial connection for wall-mounted remote control EKWHCTRL1 (respect AB polarity)"; the plug is printed "+ A B -"; "CP not used in this version"; board drawing shows an "ASCII" / "RTU" jumper, DIP "A B" "C D", a "COMM" connector.
- p10 table: "AIR Air probe optional (*)", footnote "* Alternatively, connect the wall-mounted controller EKWHCTRL1 to the air probe".

## EKWHCTRL1 (pp11–13) → [[entities/ekwhctrl1]]
- p11: "The wall-mounted remote control EKWHCTRL1 is an electronic thermostat (fitted with an optional temperature probe which can be remotely installed in one of the fan coils connected to it) with the possibility to control one or more units (up to max. 30) fitted with an electronic controller for remote control EKWHCTRL0."
- p11 location: "away from doors and/or windows and from heat sources (radiators, fan coils, hobs, direct sunlight), on internal walls and around 1.5m from the floor." Figure "1,5 m" with OK / NO positions (above a hob, above a fan coil). **No distance from heat sources is given.**
- p11 mounting: "The wall-mounted remote control is inside the pre-assembled package, therefore prior to affixing to the wall, the two parts should be separated by unhooking the two protruding teeth on the rear (A)." (label A ambiguous in the figure). "Use the base of the controller (ref. B in diagram) to trace the fixing points on to the wall (use two opposing holes)." Steps: "drill holes in the wall; pass the cables through the window on the base; fix the base of the controller to the wall using suitable screws and wall plugs; make the electrical connections then close the controller taking care not to crush the conducting wires." Two screws through slotted holes; **no screw size**. **2026-12-01 photo:** this installation's base is fixed with two screws in opposing slots (left / right, mid-height), plus a top-centre cable window; agrees with p11 ([[sources/ekwhctrl1-panel-photos-2026-11-28]]).
- p12 terminal block: location not stated in the text. The figure shows a single 10-way block (ref A) in a shell with corner hooks and lower teeth, likely the rear of the front unit *(inferred, medium)*. Ref "C" unexplained. **2026-12-01: confirmed by photo** for this installation: the strip (10 positions, "PC" silk legible) is on the PCB on the rear of the front unit, not on the base ([[sources/ekwhctrl1-panel-photos-2026-11-28]], `datasheet-reader`, image read visually). Strip printed **"+ A B - [contact] A A B B -"**, with **"FAN COIL"** beside "+ A B -" and **"PC"** beside "A A B B" (image-verified at 400 dpi).
- p12 wires: "Rigid or flexible wires with a 0.2 to 1 mm² cross-section … If the wires have wire end ferrules with a plastic collar, the maximum cross-section reduced to 0.75 mm²."; strip length 8 mm.
- §4.3 CP: "On closing the contact connected to the CP input (ref. A) the panels are placed into stand-by."; polarity note for multiple PCBs.
- p13 §4.4 power: "- connect the + and - power terminals on the wall mounted terminal block, 5V DC, to one of the boards EKWHCTRL0, respecting polarity."
- p13 RS485 (left column): "Connect the RS485 line of the wall-mounted remote control to one or more (up to a maximum of 30) devices fitted with electronics for remote control EKWHCTRL0 using a suitable two-core cable for serial connections RS485 keeping the power supply cables separate."
- p13 figure: 4 wires panel "+ A B -" → first N540022B "+ A B -"; dashed "RS485" A, B to a second board ending in "120 Ω"; L / N + "230V" only to the boards (L / N terminals 4 / 2); panel 6-way "[contact] A A B B -" with only CP wired (contact ↔ last "-"). **No L / N on the wall control.** Whether the "-" of "A A B B -" is common with the "-" of "+ A B -" is not stated.
- p13 RS485 rules (scoped to the panel ↔ EKWHCTRL0 line): "Chase out the wall in order to minimise the length of the leads", "complete the line with the supplied 120 Ω heating element" (sic), "do not make "star" connections", "The RS485 cable connection is polarised, respect the "A" and "B" indications on every periphery connected (for connecting, it is preferable to use a shielded two-core cable with a minimum thickness of 0.35 mm2)", max 30 devices. **Nothing** on "A A B B -" / PC termination, cabling or settings.
- **No dimensions and no dimension drawing anywhere** in the manual.

## Sensors and setup menu (pp16–18) → [[concepts/device-addressing]]
- Optional remote probe (p11, above). p17 "ot Offset probe T" (room temperature probe) "- 9 °C to + 12 °C, at variations of 0,1 °C". p18 "oh Offset probe HR" (humidity probe) "-9 to 9", "- 9 °C to + 9 °C, at variations of 1 °C" (unit as printed). The built-in sensor location is not stated; built-in T / HR is *(inferred)* from ot / oh plus [[sources/ekwhctrl-modbus-quick-reference-r03]].
- p16: "Through the remote control, the access to Setup menu will be available from display off"; press "ON" 10 s until "Ad". Items: "Ad Reserved ("01" default)", "uu Reserved", "Ub" buzzer 00–03, "br" brightness 00–01, "di Digital input" (CP default / CO / CC, p17), "rZ", "rb" Reserved, "Fr Factory reset" ("YS" / "no"), "ot", "oh", "Sc Scale", "rE Reserved". "Ad" = address is *(inferred)* only.

## Pages touched in the wiki
[[entities/ekwhctrl1]], [[entities/ekwhctrl0]], [[entities/inn-fr-b32]], [[entities/ekrtctrl1]], [[concepts/modbus-rs485-link]], [[concepts/device-addressing]], [[concepts/bus-topology]], [[concepts/flag-registers]], [[concepts/register-map]], [[concepts/node-power-supply]] (Conflict D1), [[concepts/productization]] (enclosure). Photo check of p11 / p12: [[sources/ekwhctrl1-panel-photos-2026-11-28]]. Companion register document: [[sources/ekwhctrl-modbus-quick-reference-r03]].
