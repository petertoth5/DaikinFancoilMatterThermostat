---
title: EKRTCTRL1 wall control
type: entity
sources: ["EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf", "EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf", "EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf"]
updated: 2026-12-01
---

# EKRTCTRL1

Wall-mounted fancoil control. Per p2, EKRTCTRL1 setups use the ModBus connector on the fancoil PCB ([[entities/inn-fr-b32]], shown as N540022B) *(inferred from the p2 figure, [[sources/n420384a-english]])*.
Board connections (legend, p2): ModBus serial, H2 hot-water probe (10 kΩ), optional AIR probe, M1 DC-inverter fan motor, CP presence input, Y1/N-EV1 water valve (230 V/50 Hz, 1 A), L-N 230 V/50 Hz supply, BO boiler contact and CH chiller contact (free contacts, max 1 A). H4 probe terminal also shown on diagram.
Terminal polarity label conflicts between sources: see [[concepts/modbus-rs485-link]].
Address can be set from keypad: [[concepts/device-addressing]].
Also covered (with EKRTCTRL2) by [[sources/n420250a-installation-manual]] (cover p1; shared setup menu pp16–18 "SETUP MENU FOR EKRTCTRL1 - EKWHCTRL1 - EKRTCTRL2"); not captured in detail because EKRTCTRL1 is not installed here.
