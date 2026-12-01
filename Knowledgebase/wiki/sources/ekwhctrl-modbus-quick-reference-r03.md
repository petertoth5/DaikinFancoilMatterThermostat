---
title: EKWHCTRL0 / EKWHCTRL1 Modbus quick reference (B32 and M6), 2021-05-27 r03
type: source
sources: ["Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf"]
updated: 2026-12-01
---

# EKWHCTRL0 and EKWHCTRL1 – Modbus quick reference (r03)

Raw file: `Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf` (8 pages; added to raw by the user 2026-12-01). Doc "B" in the 2026-12-01 capture.

**How it was read:** `datasheet-reader`, 2026-12-01, **all pages rendered and read as images**; PDF page = printed page. A text-layer check (`pdftotext`) by the wiki-keeper only confirmed a few quotes. Everything below is from that report unless marked *(inferred)*.

## Identity
- p1 title: "EKWHCTRL0 and EKWCTRL1 - Modbus quick reference" (sic, "EKWCTRL1"); "Latest revision: 2021-05-27 r03"; Daikin logo; footer "This document is strictly confidential and contains proprietary information of Innova S.r.l." (OEM = Innova, per this footer).
- p1 products table: "EWKHCTRL0" (sic), commercial code tbd, "Fancoil on-board control", "Release 3.2 and up"; "EWKHCTRL1 / EWKHCTRL1A" (sic), "Fancoil wall control", "Release 2.3 and up".
- Sections "2 EKWHCTRL0" (pp2–5) and "3 EKWHCTRL1 / EKWHCTRL1A" (pp6–8).

## Serial settings
- **EKWHCTRL0 (p2):** "9600-8N1", "Modbus RTU (on-board jumper closed at power-on)", "Modbus Address: 1", "FC03: Read holding registers (max reg. for single request: 3)", "FC06: Write single register", "Minimum time between Modbus commands: 150 ms".
- **EKWHCTRL1 / 1A (p6):** "9600-8N1 (*PC* port)", "Modbus RTU", "Modbus Address: 1", FC03 max 3 registers per request, FC06, 150 ms minimum between commands.
- Reg 200 ADR: min 1, max 255, default 1, R/W, "Modbus slave address"; "The change is immediately effective." (p5, p8).
- **Not stated:** exception codes, broadcast, response time, other function codes.

## EKWHCTRL1 registers (pp6–7)
"Reg.#" printed in decimal; the addressing base is not stated. The overlapping numbers 105, 200, 201, 231, 233 match the N420384A map and the live reads, so on-wire = printed *(inferred)* ([[concepts/register-map]]).

| Reg | Name | Description | Unit | R/W | Default | Min | Max |
|---|---|---|---|---|---|---|---|
| 18 | T_AIR | Control air temperature | 0.1 °C | R | – | – | – |
| 20 | RH | Relative humidity | % | R | – | – | – |
| 105 | Alarms | Unit alarms | – | R | – | – | – |
| 198 | Release | FW release | 0.1 | R | – | – | – |
| 199 | ID | FW identifier | – | R | "1141 (M5)" / "1181 (M6, M6-IAQ)" | – | – |
| 200 | ADR | Modbus slave address | – | R/W | 1 | 1 | 255 |
| 201 | PRG | Program | – | R/W | – | – | – |
| 231 | SP | Air temperature set-point | 0.1 °C | R/W | 200 | 50 | 400 |
| 233 | MAN | Mode selection auto=0 man_heat=3 man_cool=5 | – | R/W | auto | – | – |

- 201 bits: .[2-0] Mode "auto=000 min=001 night=010 max=011" (default auto); .4 Lock "keys_locked=1 keys_unlocked=0"; .7 Stby "standby=1 on=0" (default on).
- 105 bits: .0 comm "Comm. error"; .1 air_fault "AIR probe fault"; .10 air_clean "Air filter needs cleaning"; .13 sens_fail "On-board sensor failure".
- p8 main commands (action numbers, not registers; the same list also appears for EKWHCTRL0 on p5 in the text layer): "200 Get room air temperature — Read register T_AIR"; "210 Get room air quality index — Read register IAQ"; "211 Get TVOC concentration"; "212 Get CO2 concentration"; "300 Change Modbus slave address — Write new address to register ADR." (actions 200 and 300 seen in the text layer only, `pdftotext`, wiki-keeper 2026-12-01; 210–212 image-verified.) **The register numbers of IAQ / TVOC / CO2 are not given.**
- Alarm check (p8): "Read bits comm | air_fault | air_clean | sens_fail from register Alarms. If the corresponding bit is 1, the alarm is active."

## EKWHCTRL0 registers (pp2–4)
- Same 201 ("Program/speed"), 231 ("Temperature set-point"), 233, 18, 198, 200 ("Modbus address"); 199 default "1085 (B32/B62)".
- 104 "Status": .0 "Cooling active", .1 "Heating active", .2 "-", .3 "-", .4 "Fan stop for inadequate H2 temperature", .5 "Fan stop for inadequate H4 temperature", .6 "Stop for inadequate water temperature trend", .7 "-", .8 "Antifreeze active", .9 "Alarm active", .10 "Reserved", .11 "Standby active", .12 "Master comm. timeout (when using *remote mode*)", .13 "Missing H2 probe (only for selected units)", .14 "Missing H4 probe (only for selected units)", .15 "-".
- 105 "Alarms": .0 "Comm. error", .1 "AIR probe fault", .2 "H4 probe fault", .3 "Inadequate water temperature", .4 "H2 probe fault", .5 "H4 temperature outside limits", .6 "Heating res. high temperature", .7 "Fan motor failure", .8 "GRID switch open", .9 "H2 temperature outside limits", .10 "Air filter needs cleaning", .11 "Lock for inadequate H2 temperature", .12 "Lock for inadequate H4 temperature"; bits 13–15 not listed.
- 104 is listed only under EKWHCTRL0, yet 104 answers via the panel on site ([[concepts/flag-registers]]).

## Conflicts and extensions vs the existing wiki (recorded on the target pages)
- C1 FC03 max 3 registers vs on-site `mb read 200 4` OK → [[concepts/register-map]], [[concepts/modbus-rs485-link]].
- C2 air temperature 18 T_AIR vs N420384A 000 T1 → [[concepts/register-map]].
- C3 233 default "auto" vs N420384A default 3 → [[concepts/register-map]].
- C4 105 bits 11 / 12 / 13 vs N420384A; C5 104 bit 10 "Reserved" vs "test"; C6 104 bit 12 "Master comm. timeout (remote mode)" → [[concepts/flag-registers]].
- E1 port roles ("PC port"), E3 150 ms minimum between commands → [[concepts/modbus-rs485-link]], [[concepts/bus-topology]].
- E5 198 / 199 firmware registers, E6 199 "1085 (B32/B62)" → [[concepts/register-map]], [[entities/inn-fr-b32]].

Related: [[entities/ekwhctrl1]], [[entities/ekwhctrl0]], [[concepts/device-addressing]]. Companion manual: [[sources/n420250a-installation-manual]].
