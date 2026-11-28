---
title: "Phase-1 site capture b: read image, D.2–D.8 (2026-11-28)"
type: source
sources: ["phase1-probe-2026-11-28-b-read-image.log", "phase1-probe-2026-11-28-measurement-log.md"]
updated: 2026-11-28
---

# Phase-1 site capture b (read image, D.2–D.8)

Raw: `phase1-probe-2026-11-28-b-read-image.log`: a `script` capture of `idf.py -C firmware -p /dev/ttyACM0 monitor`, 5435 lines (the last line is cut off mid-line). The user copied it into `raw/` on 2026-11-28. According to the caller it is byte-identical to the project file `docs/phase1-probe/site-2026-11-28-d.log` (`cmp` by the orchestrator). How this page was built: the wiki agent read all non-routine lines (everything except plain `POLL ... OK` lines) and every per-register value change in the POLL lines, by local inspection (ANSI escapes stripped, line numbering kept). Line numbers are the raw file's lines. `T` / `H` = ms since boot.

## Span and image
- `Script started on 2026-11-28 13:05:38+01:00` (line 1), followed by a POWERON boot (line 9). There is no `Script done` line. The file ends mid-line at `T 3907562 130 1 POLL 24` (line 5435), i.e. ≈ 65 min after boot. The rest of the session is not in the file. That this is `script`'s block buffering is *(inferred)*.
- Image: **read image** `6654669-dirty` (line 47), with the same checksum-mismatch warning as capture a (line 50). Wiring, address setting and panel actions are user statements, not in this file.
- Checklist steps covered: D.2, D.3, D.5, D.6 / D.7 (as register changes), and D.8 (counters). Nothing for C, D.4, D.9–D.11 or E.

## D.2: boot and status
- The header was truncated to `# dmt-` (line 67). Then `# silence ok, polling on` (line 72) and `H 5063 ONLINE` (line 73). The first pass also polled 001 and 009: `T 6412 ... POLL 001 1 EXC 02`, `T 6632 ... POLL 009 1 EXC 02` (lines 80–81).
- `mb status` (lines 136–147, typed between T 46222 and T 50072): health ONLINE, `boot silence: 5000 ms, activity 0`, log on / dropped 0, stack minimum free 2768 B, write compiled out, **`gap_bytes 0 max_byte_interval_us 1046`**, faults 0.
- First values: 000 `00b4`, 008 `00dc`, 104 `8802`, 201 `0083`, 231 `00dc`, 233 `0003` (lines 74–79). 202 `00a0`, 203 `0118`, 245 `00c8`, 246 `00f0` (lines 83–86).

## D.3: `mb probe` sweep and `mb regs`
- `mb probe` was typed at T ≈ 125 s (lines 244–248). It sent **32 SWEEP lines**, `T 127802` (line 257) to `T 137522` (line 300). **OK:** 000 `00b4`, 008 `00dc`, 104 `8802`, 105 `0000`, 200 `0001`, 201 `0083`, 202 `00a0`, 203 `0118`, 209 `0000`, 210 `0190`, 211 `0226`, 212 `02a8`, 213 `044c`, 214 `05dc`, 215 `06a4`, 218 `012c`, 219 `00c8`, 221 `0000`, 222 `0000`, 231 `00dc`, 233 `0003`, 242 `ffec`, 245 `00c8`, 246 `00f0`, 247 `0000`. **EXC 02:** 001, 009, 015, 230, 234, 243, 244. No TIMEOUT, no BADFRAME. SWEEP `dur_ms` is 120–130.
- `mb regs` (lines 423–454, at T ≈ 231 s) shows the same values with the firmware scaling, e.g. 000 18.0, 242 −2.0, 218 30.0, 219 20.0. The table has a `*` column (starred) and per-register counters (`ok` / `fail` / `exc`). Example: 001 `fail 2 exc 02` (boot pass plus sweep).

## D.5: block reads
- `T 327005 127 1 MANUAL 200 4 OK 0001 0083 00a0 0118` (line 582).
- `T 333682 130 1 MANUAL 000 2 EXC 02` (line 590).
- `T 340752 120 1 MANUAL 242 4 EXC 02` (line 601).

## D.6 / D.7: register changes in the POLL / MANUAL lines
What the panel did and who pressed what is not in the file; that comes from the user. The file shows only the register changes:

| T (ms) | Line | Change |
|---|---|---|
| 455532 / 455762 | 751 / 752 | 104 `8802` -> `8002`, 201 `0083` -> `0003` (last old values at 450532 / 450752, lines 745–746) |
| 460072 / 460322 | 755 / 756 | `POLL 000 1 BADFRAME` (dur 150), `RETRY 000 1 OK 00b4` |
| 615992 / 620302 | 964 / 967 | 231 / 008 `00dc` -> `00e1` |
| ≈ 711 s | 1087–1118 | `mb regs`: 000 `0x00B7` 18.3, 008 / 231 `0x00E1` 22.5, 104 `0x8002`, 201 `0x0003` |
| 765302 / 765992 | 1186 / 1189 | 008 / 231 `00e1` -> `00dc` |
| 830762; 842387 | 1305; 1321 | 201 `0003` -> `0001`; `MANUAL 201 1 OK 0001` |
| 885752; 898340 | 1379; 1395 | 201 -> `0000`; MANUAL `0000` (dur 132) |
| 930762; 941422 | 1441; 1457 | 201 -> `0003`; MANUAL `0003` |
| 985762; 988834 | 1515; 1519 | 201 -> `0002`; MANUAL `0002` |
| 1040762 / 1085762; 1092210 | 1589 / 1643; 1659 | 201 -> `0000` -> `0003`; MANUAL `0003` |
| 1142896 | 1721 | `MANUAL 233 1 OK 0003` |
| 1151192 / 1155512 | 1739 / 1742 | 233 `0003` -> `0005`, 104 `8002` -> `8000` |
| 1182231 | 1777 | `MANUAL 233 1 OK 0005` (dur 131) |
| 1220522 / 1221212 | 1828 / 1831 | 104 -> `8002`, 233 -> `0003` (last `0005` at 1216222, line 1825) |
| 1225072 / 1225682 | 1832 / 1833 | `POLL 000 1 BADFRAME` and `RETRY 000 1 BADFRAME` (both dur 510); `H 1226192 DEGRADED`, `H 1226422 ONLINE` (lines 1834, 1836). Next POLL 000 at `T 1285072` (line 1902) |
| 1293158 | 1915 | `MANUAL 233 1 OK 0003` |
| 1325512 / 1325742; 1336882 | 1954 / 1955; 1977 | 104 `8002` -> `8802`, 201 `0003` -> `0083`; MANUAL 201 `0083` |
| 1354200; 1355512 | 1997; 2000 | MANUAL 201 `0003`; 104 `8802` -> `8002` |
| 1360072 / 1360682 | 2004 / 2005 | `POLL 000 1 BADFRAME` (dur 510), `RETRY 000 1 OK 00be` |

- So there are **4 BADFRAME transactions in 3 episodes**, all on reg 000. There are no others in the file. After `T 1360682` there is no TIMEOUT, BADFRAME, EXC or ERROR up to the end.
- Never changed in the file: 105 `0000`, 202 `00a0`, 203 `0118`, 245 `00c8`, 246 `00f0`, 247 `0000`.
- 000 drifted from `00b4` (18.0) to `00ce` (20.6 °C) by T ≈ 3840 s.

## D.8: counters
- `mb stats` (lines 4135–4140, typed after `T 2996202`, line 4134): **txns 3933: ok 3918 timeout 0 exception 11 bad_frame 4 error 0**; retries 3, health_probes 0, sweeps 32, manual 13; error rate 0.1 %; offline entries 0; `latency ms (answered): min 120 median 140 max 132` (median above max as printed).
- `mb status` at T ≈ 3020 s (lines 4177–4188): **`gap_bytes 529 max_byte_interval_us 120435`**, faults 0, activity 0, stack 2768 B. The same counter values appear in seven more `mb status` outputs up to T ≈ 3307 s (lines 4301–4312, 4375–4386, 4453–4464, 4471–4482, 4507–4518, 4525–4536, 4632–4644). No counter output after that.
- From the boot there are no `mb status` outputs between T ≈ 46 s and T ≈ 3020 s, so the file does not show when `gap_bytes` rose from 0.
- `dur_ms` over all OK lines in the file: 120–132 (POLL / SWEEP 120 or 130; MANUAL 122–132). BADFRAME lines: 150 and 510.
- End: at T ≈ 3861–3870 s `close`, `exit`, `exit ()` and `exit()` were typed and each got `Unrecognized command` (lines 5367–5380). The file has **no `mb poll off`** and no final D.8 snapshot (W4 procedure step 1). ~~Whether they happened after the capture ended is not recorded (open).~~ **Answered 2026-11-28 (orchestrator, from the session, not in raw):** they did not happen; the monitor process was killed (`kill 487279`, port lock) before a final `mb poll off` / D.8 snapshot. The last counters are the T ≈ 2996 s `mb stats` and the T ≈ 3021–3307 s `mb status` lines; polling ran to ≈ T 3907 s with no further errors visible in the POLL lines. The measurement log ([[sources/phase1-probe-2026-11-28-measurement-log]], where this file is `site-2026-11-28-d.log`) records the missing ≥ 60 min snapshot as a deviation.

## Used on
[[concepts/firmware-architecture]] (section 7 D.2–D.8 entries, exit-status table), [[concepts/register-map]], [[concepts/flag-registers]], [[concepts/web-restriction-flags]], [[concepts/bus-topology]], [[concepts/device-addressing]], [[entities/ekwhctrl1]], [[concepts/modbus-rs485-link]]. Siblings: [[sources/phase1-probe-2026-11-28-a]], [[sources/phase1-probe-2026-11-28-c]].
