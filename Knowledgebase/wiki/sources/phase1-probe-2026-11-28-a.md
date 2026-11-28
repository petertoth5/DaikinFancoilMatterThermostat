---
title: "Phase-1 site capture a: on-site B.16 and first wired boot (read image, 2026-11-28)"
type: source
sources: ["phase1-probe-2026-11-28-a-bench-c.log", "phase1-probe-2026-11-28-measurement-log.md"]
updated: 2026-11-28
---

# Phase-1 site capture a (B.16 + first wired boot)

Raw: `phase1-probe-2026-11-28-a-bench-c.log`: a `script` capture of `idf.py -C firmware -p /dev/ttyACM0 monitor`, 343 lines (the last line has no final newline). The user copied it into `raw/` on 2026-11-28. According to the caller it is byte-identical to the project file `docs/phase1-probe/site-2026-11-28.log` (the orchestrator checked this with `cmp`; the wiki agent did not repeat that check). This page was written from the wiki agent's own full read of the file. Line numbers are the raw file's lines. `T` / `H` values are ms since the node booted. Line format: `T <ms> <dur_ms> <addr> <kind> <reg> <qty> <result> [data]` (from the lines themselves; semantics in [[concepts/firmware-architecture]] section 3).

## Span and image
- `Script started on 2026-11-28 12:22:00+01:00` (line 1). The capture has no `Script done` line; it ends at `T 190302` of the second boot (line 343).
- Image: **read image**, `App version: 6654669-dirty`, compile time Nov 27 2026 20:48:41 (lines 47–48). idf_monitor warned `Checksum mismatch between flashed and built applications` (line 50). The bootloader printed `Detected size(16384k) larger than the size in the binary image header(2048k)` (line 62).
- Two parts: **(1) on-site B.16** (one boot, A/B open), then a USB disconnect (line 125, `device reports readiness to read but returned no data` / `Waiting for the device to reconnect`); **(2) the first wired boot** (A/B connected to the panel). The monitor caught this boot only from `T 25302`, so there is no boot banner and no silence-check line for it.
- Whether A/B were open in part 1 and wired in part 2, how they were wired, and the C.1–C.5 measurements are **not in this file**. They are user-reported in [[sources/phase1-probe-2026-11-28-measurement-log]] (captured 2026-11-28; this file is `site-2026-11-28.log` there) ([[concepts/firmware-architecture]] section 7).

## Part 1: on-site B.16 (lines 7–124)
- One POWERON boot (line 9). The header was truncated to `# dmt-` (line 67), which is the known console-init race. Then `# silence ok, polling on: mb poll off to stop` (line 72) and `H 5063 ONLINE` (line 73).
- Lines 74–87: POLL + RETRY of 000 / 008 / 104 / 201 / 231 all **TIMEOUT** (`dur_ms` 510–518), `H 6192 DEGRADED`, `H 11072 OFFLINE`, then `HEALTH 000` TIMEOUT at 41072 / 71582 / 102092 / 132602 (lines 86–87, 111–112). There is no BADFRAME and no latch.
- `mb log on` reprinted the header `# dmt-probe v1 addr=1 baud=9600 fw=6654669-dirty` (line 90).
- `mb status` (lines 94–104): bus UART 1 TX 5 / RX 4 / DE 6, 9600 8N1; addr kconfig 1 current 1; gap 100 ms, timeout 500 ms, retries 1, offline_after 5; periods fast 5 s / slow 60 s / offline probe 30 s; health OFFLINE; `boot silence: 5000 ms, activity 0`; log on, dropped 0; `bus_task` stack minimum free **2768 bytes**; `write: compiled out`; `gap_bytes 0 max_byte_interval_us 0`; faults 0.
- `mb stats` (lines 106–110): txns 12, ok 0, timeout 12, exception 0, bad_frame 0, error 0; retries 5, health_probes 2, sweeps 0, manual 0; error rate 100.0 %; offline entries 1; latency min / median / max 0.
- `mb poll off` gave `H 162425 STOPPED` (line 114). `exit` and `exit()` were typed and answered with `Unrecognized command` (lines 118–121).

## Part 2: first wired boot (lines 127–343)
- **217 POLL lines, all `OK`**, from `T 25302` (line 127) to `T 190302` (line 343). No TIMEOUT, EXC, BADFRAME or ERROR, no H line. `dur_ms` is 120 or 130 on every line.
- Fast set every 5 s: 000, 008, 104, 201, 231, 233. Slow set every 60 s (at T ≈ 66.4 s, 126.4 s and 186.4 s, lines 180–185, 258–263, 336–341): 105, 202, 203, 245, 246, 247.
- Values: 000 `00b3`, with `00b4` from `T 145072` (line 282; `00b3` once more at 150072); 008 `00dc`; 104 `8802`; 201 `0083`; 231 `00dc`; 233 `0003`; 105 `0000`; 202 `00a0`; 203 `0118`; 245 `00c8`; 246 `00f0`; 247 `0000`.
- So the panel answered FC03 qty 1 at address 1 from the first wired boot on (observed). Wiring, panel state and the reason for the late monitor attach are user / orchestrator statements ([[concepts/firmware-architecture]] section 7 "On-site D.1 result / D.2").

## Used on
[[concepts/firmware-architecture]] (section 7 B.16 and D.1 result / D.2 entries), [[concepts/bus-topology]], [[concepts/register-map]], [[entities/ekwhctrl1]]. Sibling captures: [[sources/phase1-probe-2026-11-28-b]] (read image, D.2–D.8), [[sources/phase1-probe-2026-11-28-c]] (write image, B.W, E, D.9–D.10).
