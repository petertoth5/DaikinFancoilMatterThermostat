---
title: EKWHCTRL0 kit
type: entity
sources: ["EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf", "EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf", "EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf", "Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf"]
updated: 2026-12-01
---

# EKWHCTRL0

Kit that can only be installed together with [[entities/ekwhctrl1]]. No [[entities/inn-fr-b32]] connection needed in that case, since EKWHCTRL1 has a dedicated serial port. Its registers are part of the shared [[concepts/register-map]].

## From N420250A-06 and the Modbus quick reference (captured 2026-12-01; `datasheet-reader`, pages read as images)
- **Fancoil on-board control:** the quick reference calls it "Fancoil on-board control", release 3.2 and up (printed "EWKHCTRL0", sic) ([[sources/ekwhctrl-modbus-quick-reference-r03]] p1).
- **Board = N540022B = INN-FR-B32** *(inferred)*: the EKWHCTRL0 wiring in [[sources/n420250a-installation-manual]] pp9, 10, 13 uses the N540022B drawing, and the quick-reference EKWHCTRL0 firmware ID default is "1085 (B32/B62)" ([[sources/ekwhctrl-modbus-quick-reference-r03]] p4). See [[entities/inn-fr-b32]].
- **Panel link:** p10 "-AB+ serial connection for wall-mounted remote control EKWHCTRL1 (respect AB polarity)" (plug printed "+ A B -"); "CP not used in this version"; the board has an "ASCII" / "RTU" jumper, DIP "A B" "C D" and a "COMM" connector ([[sources/n420250a-installation-manual]] p10).
- **Broadcast:** "A remote control can be connected to a maximum of 30 fan coils that will be controlled in broadcast mode (simultaneous commands to all fan coils)." ([[sources/n420250a-installation-manual]] p9). The quick reference says nothing about broadcast.
- **Communication error:** "The circuit board expects continuous information exchange on the serial line with the wall-mounted control EKWHCTRL1. If this exchange is lost for more than 5 minutes, an error warning is displayed and the unit deactivated." → "6 flashes + pause" ([[sources/n420250a-installation-manual]] p9). This concerns the panel ↔ EKWHCTRL0 link ("+ A B -"), not "A A B B -" *(inferred)*; see [[concepts/flag-registers]] 300 s note.
- **Its own Modbus (quick reference p2):** "9600-8N1", "Modbus RTU (on-board jumper closed at power-on)", address 1, FC03 (max 3 registers per request), FC06, 150 ms minimum between commands. Not used by this project (the node talks only to the panel's "A A B B -") *(inferred from the topology, [[concepts/bus-topology]])*.
- **Air probe:** "AIR Air probe optional (*)", "* Alternatively, connect the wall-mounted controller EKWHCTRL1 to the air probe" (p10).
- **Probable printing error:** p9 §3.1 twice says "wall-mounted remote control EKWHCTRL0" where EKWHCTRL1 is meant *(inferred)*.
