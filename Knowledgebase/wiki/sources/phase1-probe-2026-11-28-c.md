---
title: "Phase-1 site capture c: write image, B.W, control test E, D.9 / D.9x, D.10 (2026-11-28)"
type: source
sources: ["phase1-probe-2026-11-28-c-write-image.log", "phase1-probe-2026-11-28-measurement-log.md"]
updated: 2026-11-28
---

# Phase-1 site capture c (write image)

Raw: `phase1-probe-2026-11-28-c-write-image.log`: a `script` capture of `idf.py -C firmware -B firmware/build_write -p /dev/ttyACM0 monitor`, 871 lines. The user copied it into `raw/` on 2026-11-28. According to the caller it is byte-identical to the project file `docs/phase1-probe/site-2026-11-28-w.log` (`cmp` by the orchestrator). How this page was built: the wiki agent read every non-routine line (local inspection, ANSI escapes stripped, line numbering kept). Line numbers are the raw file's lines. `T` / `H` / `W` / `A` = ms since boot.

## Span and image
- `Script started on 2026-11-28 14:20:48+01:00` (line 1), followed by a POWERON boot (line 9). `Script done on 2026-11-28 14:46:49+01:00 [COMMAND_EXIT_CODE="0"]` (line 871).
- Image: **write image**, `App version: f5f78f5-dirty`, compile time Nov 28 2026 14:18:32 (lines 47–48). There is no checksum-mismatch warning.
- **`mb log off` at T ≈ 205 s** (lines 377–379). The last POLL line is `T 205602` (line 380). After that, only W / A / H lines, the PRE / WRITE / VERIFY `T` lines and command outputs are recorded.
- Covered: boot / B.W.1–B.W.7, E.0 counters, E.2, E.3, E.5, the after-E state, D.9 / D.9x (counters only), D.10. **Not in the file:** the flashing itself, the wiring, panel displays and key presses, and D.11. Those are user-reported in [[sources/phase1-probe-2026-11-28-measurement-log]] (this file is `site-2026-11-28-w.log` there).

## Boot and B.W
- **Full header at boot:** `# dmt-probe v1 addr=1 baud=9600 fw=f5f78f5-dirty writes=console` (line 70), then `# silence check: started 5 s` (line 71), `# silence ok, polling on` (line 73) and `H 5133 ONLINE` (line 74). 001 / 009 EXC 02 at T 6482 / 6702 (lines 81–82).
- Start values (lines 75–80, 83–88): 000 `00d0`, 008 `00dc`, 104 `8002`, 201 `0003`, 231 `00dc`, 233 `0003`; 105 `0000`, 202 `00a0`, 203 `0118`, 245 `00c8`, 246 `00f0`, 247 `0000`.
- `mb status` (lines 185–197): ONLINE, activity 0, stack minimum free **2592 bytes**, `write: disarmed, budget 40/40, failures 0/3`, `restore set: none`, `gap_bytes 0 max_byte_interval_us 1045`, faults 0. The next `mb status` (lines 280–292) shows `max_byte_interval_us 1047`.
- Refusals: `W 91517 REFUSED sp disarmed` (line 211), `W 105802 REFUSED standby disarmed` (line 228). `mb write arm 29` (line 244) and `mb write sp 40.1` (line 271) each printed the usage text and `Command returned non-zero error code: 0x1 (ERROR)`.
- `mb stats` (lines 382–386): txns 277, ok 275, exception 2, bad_frame 0; `kinds: retries 0 health_probes 0 sweeps 0 manual 0 pre 0 write 0 verify 0`.

## E.0 (pre-arm soak)
- Repeated `mb stats` up to **txns 668: ok 666 timeout 0 exception 2 bad_frame 0 error 0**, error rate 0.0 %, offline 0 (lines 585–625). `mb status` up to line 559: `gap_bytes 0 max_byte_interval_us 1047`.
- `mb regs` (lines 401–432): 000 `0x00D1` 20.9; 201 / 231 / 233 / 202 / 203 / 245 / 246 / 247 / 105 / 104 ok fresh. The registers polled only by the read image's sweep (200, 209–222, 230, 234, 242–244) and 015 show `unknown`.

## E.2, E.3 (setpoint), E.5 (fan)
| T (ms) | Lines | Event |
|---|---|---|
| 520102 | 627–628 | `A 520102 ARMED 120 s budget 40`; `A 520102 RESTORE_SET 201=0003 233=0003 231=00dc` |
| 590702 | 630 | `A 590702 EXTENDED 120 s left budget 40` |
| 598955–599532 | 632–636 | `sp 225`: PRE 231 OK `00dc` (126), WRITE 231 OK `00e1` (130), VERIFY OK `00e1` (120), `W 599532 DONE 231 00dc -> 00e1 budget 39` |
| 637507–638092 | 638–642 | `sp 220`: DONE `00e1 -> 00dc` budget 38 |
| 648462–649052 | 644–648 | `sp 225`: DONE budget 37 |
| 650553 | 650 | `W 650553 REFUSED sp pacing 3499` |
| 656010–656652 | 652–656 | `sp 220`: DONE budget 36 |
| 706402 | 658 | `A 706402 EXTENDED 120 s left budget 36` |
| 715744–716402 | 660–664 | `fan silent`: DONE 201 `0003 -> 0001` budget 35 |
| 724552–725142 | 666–670 | `fan night`: DONE `0001 -> 0002` budget 34 |
| 732012–732602 | 672–676 | `fan auto`: DONE `0002 -> 0000` budget 33 |
| 737782–739162 | 678–683 | `fan max`: PRE 201 OK `0000` (130), **WRITE 201 BADFRAME (530)**, **VERIFY 201 BADFRAME (520)**, `W 739162 FAIL 201 write_BADFRAME failures 1/3`, `A 739162 DISARMED failure` |
| 741282–744432 | 684–687 | `H 741282 DEGRADED`, `H 743342 ONLINE`, `H 744202 DEGRADED`, `H 744432 ONLINE` |
| 747867 | 689 | `A 747867 REFUSED arm stale 201` |
| 752154 | 691 | `W 752154 REFUSED fan disarmed` |
| **853783** | 693 | **`A 853783 ARMED 120 s budget 40`** (second arm) |
| 860135–860722 | 695–699 | **`fan auto`: `T 860135 127 1 PRE 201 1 OK 0003`**, WRITE OK `0000` (130), VERIFY OK `0000` (130), **`W 860722 DONE 201 0003 -> 0000 budget 39`** |
| 942792 / 943012 | 700–702 | `H 942792 DEGRADED`, `A 942792 DISARMED health`, `H 943012 ONLINE` |

- **`fan max` landed** (resolved 2026-11-28): the PRE 201 = `0003` at 860135 ms (line 695) shows the max write was applied; the WRITE / VERIFY BADFRAMEs were garbled replies. The "did not land" statement in the measurement log was an orchestrator relay error ([[concepts/flag-registers]] "Fan writes").
- Every OK PRE / WRITE / VERIFY took 120–130 ms. There is no FC06 resend after the BADFRAME.
- Then `mb write disarm` was typed (line 703; no output line, the node was already disarmed).

## After E
- `mb status` (lines 705–716): stack minimum free **2512 bytes** (down from 2592), `write: disarmed, budget 39/40, failures 1/3`, `restore set: 201=0003 233=0003 231=00dc`, **`gap_bytes 121 max_byte_interval_us 389924`**, faults 0.
- `mb regs` (lines 718–749): **201 `0x0000`** fresh; **231 `timeout raw 220/0x00DC ... stale age_ms 28093 ok 195 fail 1`**; 000 and 008 also show `fail 1`, 201 shows `fail 1`, 104 and 233 show `fail 0`. Which transaction each `fail 1` belongs to is not in the file *(the link of 000 / 008 to the H flaps at 741–744 s is inferred)*.
- Second `mb regs` (lines 751–782): **201 `0x0003`**, 231 ok fresh `0x00DC`, 233 3. The `mb status` after it (lines 784–795) still shows `gap_bytes 121`.

## D.9 / D.9x, D.10
- `mb pull off` (typo) printed the usage text (lines 796–808). **`H 1100942 STOPPED`** (line 810), then **`H 1238171 ONLINE`** (line 812): polling was off for **137.229 s**. There is no other STOPPED / ONLINE pair in the file.
- `mb status` after resume (lines 814–825): **`gap_bytes 198`** (+77 against line 794), `max_byte_interval_us 389924` (unchanged), faults 0, budget 39/40, failures 1/3.
- `mb regs` after resume (lines 827–858): 104 `0x8002`, 105 `0x0000`, 000 `0x00CA` 20.2, 008 / 231 `0x00DC`, 201 `0x0003`, 233 3, 247 0. All polled registers ok / fresh.
- The capture records no panel actions during the pause (the log was off, and the panel is not instrumented).
- **D.10:** `mb silence 60` gave `# silence check: started 60 s` (line 860); `mb log on` was typed during the check (line 861); then `# silence check 60s ok, polling off: mb poll on to start` (line 863) and `H 1378613 STOPPED` (line 864). The header and both silence lines were printed again (lines 865–867).

## Used on
[[concepts/firmware-architecture]] (section 7 write-image and after-E entries, exit-status table, section 8 verify-after-settle), [[concepts/register-map]] "FC06 writes", [[concepts/flag-registers]] "Fan writes", [[concepts/bus-topology]], [[entities/ekwhctrl1]], [[concepts/modbus-rs485-link]]. Siblings: [[sources/phase1-probe-2026-11-28-a]], [[sources/phase1-probe-2026-11-28-b]], [[sources/phase1-probe-2026-11-28-measurement-log]].
