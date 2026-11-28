# Phase-1 probe measurement log: site run 2026-11-28 (with bench section B of 2026-11-27)

Filled copy of `measurement-log-template.md`. **Draft by the wiki agent for the user to review**, then copy it into `Knowledgebase/raw/` together with the captures; agents never write `raw/`.

How the fields were filled:
- From the wiki: `concepts/firmware-architecture.md` section 7 (bench entry "Phase-1 bench run 2026-11-27", the on-site entries 2026-11-28), `concepts/bus-topology.md`, `concepts/register-map.md`, `concepts/flag-registers.md`, `entities/max485.md`. Those entries rest on the user's readings and console output as relayed in the sessions, not on raw documents.
- From the captures (grep and targeted reads by the wiki agent): `site-2026-11-28.log` (B.16 and the first wired boot, started 12:22:00 +01:00), `site-2026-11-28-d.log` (read image, D.2-D.8, started 13:05:38 +01:00), `site-2026-11-28-w.log` (write image, B.W, E, D.9-D.10, started 14:20:48 +01:00). `site-2026-11-28-w0.log` is a failed monitor start (port locked, 14:15:54) and holds no data.
- `t` = ms since boot, as printed in the `T` / `H` / `W` / `A` lines. Wall-clock times marked "≈" are worked out as capture start + `t`. They assume the board booted when the monitor opened (the `-w.log` starts with a POWERON boot), so they are approximate (a few seconds). For panel actions the time is when the first poll showed the change, at most one 5 s poll cycle after the keypress. Keypresses were not timed.
- Fields with no record say "not recorded" or "not done (reason)". **[DEV]** marks a deviation from the checklist or from the decided procedure.

## Header

| Field | Value |
|---|---|
| Date | site run 2026-11-28 (C, D, B.W, E); bench section B 2026-11-27; B.16 re-check on site 2026-11-28 |
| Git commit of the image (`B3.commit`) | read image: app `6654669-dirty` (phase-1 code `5dd15ff`, identical to `b8ad00d` for the phase-1 paths; dirty only from wiki / RESUME edits). Write image: app `f5f78f5-dirty` (task 019 code 019a `2d8ec44`, 019b `f65f465`), built on site (compile time 14:18:32, capture `-w.log` boot log). What made it "dirty": not recorded |
| `build-verifier`: lint and ELF check passed y/n (`B3.verifier`) | 019 builds (read and write mode): y, `build-verifier` a-g PASS (2026-11-28, before the trip). The read image `6654669-dirty`: not recorded. The write build flashed on site: not separately verified (not recorded) |
| `fw=` of first console line (`B3.fw`) | read image: `# dmt-probe v1 addr=1 baud=9600 fw=6654669-dirty` (only after `mb log on`; the boot header was cut to `# dmt-` by the console-init race). Write image: `# dmt-probe v1 addr=1 baud=9600 fw=f5f78f5-dirty writes=console` at boot (`-w.log` line 70) |
| TX / RX / DE GPIO (`B1.gpio`) | 5 / 4 / 6 (`mb status`: `bus: uart 1 tx gpio 5 rx gpio 4 de gpio 6 baud 9600 8N1`) |
| U1 marking (`B1.u1`) | illegible (photo, re-checked 2026-11-27); chip type not confirmed |
| Module supply, V (`B1.supply`) | 3.3 (ESP board 3V3 pin; the board 5 V pin cannot feed it, "IN-OUT" bridge empty) |
| Address in `# dmt-probe` line (`B3.addr`), baud (`B3.baud`) | 1, 9600 |
| Address used on site | 1 (= panel address 01, no `mb addr`) |
| Termination fitted y/n (and where) | y: only R7 (120 Ohm) on the MAX485-M at the node end. Separate 120 Ohm not fitted. No termination at the panel end (A-B ≈ 135 kOhm, inferred) |
| Mains-isolation / GND connected y/n (`C4.skip` reason if skipped) | node GND **not** connected to panel "-" (user decision; **[DEV]** from the D.1 default, A.3 would have allowed it). Node on laptop USB power. Laptop on charger or on battery: not recorded. Isolation of the panel low-voltage side: not known |

On-site wiring (user, 2026-11-28): MAX485-M, VCC 3.3 V, R7 fitted, a single 10 kOhm pull-down on DE + /RE (GPIO6), RO **direct** to GPIO4. **[DEV] The external 20 kOhm RO pull-up was removed on site** (OS4 said keep it); only the module's R1 (10 kOhm) pulls RO up. B.16 PASS with this wiring.

## Bench

Bench run **2026-11-27** (A/B open, MAX485-M with R7, VCC 3.3 V, read image `6654669-dirty`, capture `bench-2026-11-27.log`) unless a row says otherwise. B.16 was run on site on 2026-11-28. B.W was run on site on 2026-11-28 with A/B **connected**.

| Field | Value | Unit |
|---|---|---|
| `B2.ab` A-B resistance, module unpowered | 120 | Ohm |
| `B2.derel` DE to /RE continuity y/n | not recorded (B.2 gave each pin to VCC about 10 kOhm and to GND about 40 kOhm; DE and /RE were jumpered for the run) | |
| `B2.degnd` DE to GND | about 40 k (10 kOhm pull-up plus the 30 kOhm VCC-GND path, inferred) | Ohm |
| `B4.activity` boot silence activity (no slave) | 0 (B.4.3). The very first boot latched with `activity 1` (`H 5062 LATCHED`). 5 repeat boots were clean | count |
| `B4.gap` `gap_bytes` | 0 | bytes |
| `B4.maxint` `max_byte_interval_us` | 0 | us |
| `B4.faults` `faults since boot` | 0 | count |
| `B4.de_v` DE level after `mb poll off` (multimeter, DC; indirect) | 0.02 | V |
| `B4.results` all `T` lines TIMEOUT y/n; any BADFRAME y/n | y; n | |
| `B7.result` RX pull-up on: all TIMEOUT, no BADFRAME, `gap_bytes` 0 y/n | y, "passed on this run, not conclusive with R7 fitted" (decision R2; R7 pulls the module bias down to about 10-20 mV, inferred) | |
| `B8.console` console used (UART0 / USB-Serial-JTAG) | UART0, GPIO 43/44, through the CH343 | |
| `B8.bus` `mb status` first line shows `bus: uart 1` y/n | y | |
| `B9.seen` "queue free spaces" line seen y/n | n | |
| `B10.after_boot` bus_task stack high-water, after first `H` line | 2768 | bytes |
| `B10.after_silence` bus_task stack high-water, after `mb silence 1` | 2768 (3008 before polling) | bytes |
| `B11.t_lines` abort path: any `T` line before next command y/n | n | |
| `B11.status` abort path: `addr: kconfig <k> current <a>` (a not 0), `health: STOPPED`, `txns 0` y/n | y (addr current 1, STOPPED, txns 0) | |
| `B13.result` pending read cancelled (no `MANUAL 000` line) y/n | y (`H 6073 STOPPED`, no MANUAL line after `mb read 000 1` + `mb silence 1`) | |
| `B14.result` latched run (lines, refusals, DE low) or "not done" | not done (no second adapter) | |
| `B15.*` port-fault line(s) and `mb status` before/after, if any | none (no port fault occurred) | |
| `B16.activity` B.16 RO direct: boot silence activity per boot | **2026-11-28 on site**: 0 (one boot, no latch; external 20 kOhm pull-up already removed) | count |
| `B16.results` B.16: all `T` lines TIMEOUT y/n; any BADFRAME y/n | 2026-11-28: y (txns 12, timeout 12); n | |
| `B16.gap` B.16 `gap_bytes` | 2026-11-28: 0 (`max_byte_interval_us` 0, faults 0, stack 2768 B) | bytes |
| `BW.verifier` B.W.1 `build-verifier`: both builds, lint and ELF (read and write mode) passed y/n | y for the 019 builds (`build-verifier` a-g PASS, 2026-11-28). The build flashed on site: not recorded | |
| `BW.fw` B.W.1 `fw=` of the write image; header ends `writes=console` y/n | `f5f78f5-dirty`; y. Printed at boot together with `# silence check: started 5 s`, so the console-race fix works on hardware | |
| `BW.b16` B.W.2 B.16 repeated with the write image | **not done [DEV]**: A/B were connected (live slave), so TIMEOUT could not be checked. Replaced by the D.2 re-check at this boot: activity 0, all POLL OK, `gap_bytes` 0, `max_byte_interval_us` 1045, faults 0 | |
| `BW.status` B.W.3 `write: disarmed, budget 40/40, failures 0/3` and `restore set: none` y/n | y | |
| `BW.refused` B.W.4 the five disarmed refusals printed, no `T ... PRE\|WRITE\|VERIFY` line y/n | partly: the capture holds 2 refusals, `W 91517 REFUSED sp disarmed` and `W 105802 REFUSED standby disarmed`; the other three are not in the capture. No PRE / WRITE / VERIFY line: y | |
| `BW.arm` B.W.5 `A <t> REFUSED arm health` (OFFLINE and after `mb poll off`) y/n; the six syntax cases printed the usage y/n | arm-health refusal: not done (the slave was online, A/B connected). Syntax: 2 cases in the capture, `mb write arm 29` and `mb write sp 40.1`, both printed the usage; the other four: not recorded | |
| `BW.de_v` B.W.6 DE level, `kinds:` line ends `pre 0 write 0 verify 0` y/n | DE: not measured (not recorded); `kinds:` y (`... pre 0 write 0 verify 0`) | V |
| `BW.stack` B.W.7 bus_task stack high-water after B.W.1-B.W.6 | 2592 (>= 1024: pass). 2512 after E | bytes |
| `BW.slave` B.W.9 E.2-E.7 against a PC slave simulator, or "not done" | not done (no bench slave; the user declined a second adapter) | |

**[DEV] The write image was flashed on site with A/B still connected to the panel** (breaks checklist A.6 and the amended W4 rule). The panel looked normal during flashing, with no error (user). No effect was observed. B.W was then run with A/B connected instead of open.

### B.5 silence cycles (bench 2026-11-27)

| Field | Value |
|---|---|
| `B5.faults_before` `faults since boot` before | 0 |
| `B5.run1` | y (`mb silence 5` ok, no `# mb_link: ... failed` line) |
| `B5.run2` | y |
| `B5.run3` | y |
| `B5.run4` | y |
| `B5.run5` | y |
| `B5.faults_after` `faults since boot` after | 0 (unchanged) |
| `B5.probe` `mb probe` no slave: all SWEEP TIMEOUT, health STOPPED y/n | y (32 SWEEP 000..247 all TIMEOUT) |
| `B5.de_v` DE level after each `mb silence 5`, V (indirect) | 0.02 |
| `B5.heap` free heap over five cycles | not checked (no heap output in the 006 image) |

### B.6 DE timing

Not decided in phase 1. Entries below are pre-filled; none is a pass.

| Item | Result |
|---|---|
| DE low at boot without a glitch | not measured (no instrument, Q-HW1) |
| No glitch when the port opens (`uart_set_pin`, after the silence check) | not measured (no instrument, Q-HW1) |
| Rising edge before the first start bit of each request | not measured (no instrument, Q-HW1) |
| Falling edge within about 100 us after the last stop bit | not measured (no instrument, Q-HW1) |
| Worst-case DE-fall delay | not measured (no instrument, Q-HW1) |
| No DE pulse during `mb silence 5` and the close before it | not measured (no instrument, Q-HW1) |
| DE with concurrent flash/NVS activity | not done in phase 1, repeat at phase-2 bring-up (Q-HW2) |

Indirect evidence (bench 2026-11-27; multimeter DC readings average the level and cannot show a glitch or an edge time):

| Field | Value | Unit |
|---|---|---|
| `B6.de_boot` DE level during the 5 s boot window | not measured separately | V |
| `B6.de_poll_off` DE level after `mb poll off` | 0.02 | V |
| `B6.de_silence` DE level after each `mb silence 5` | 0.02 | V |
| `B6.health_before` health before the sweep | STOPPED | |
| `B6.de_probe_scrolling` reading taken while `T ... SWEEP` lines scrolled y/n | not recorded | |
| `B6.de_probe` averaged DE level during `mb probe`, no slave | 0.03 | V |
| `D8.ok` / `D8.timeout` / `D8.badframe` counts from `mb stats` on site (indirect only) | read image (≈ 50 min): 3918 / 0 / 4. Write image at E.0: 666 / 0 / 0 | count |

## On site

| Field | Value | Unit |
|---|---|---|
| `C1.photo` photo file names | both terminal blocks photographed; photos are with the user, file names not recorded | |
| `C2.aa` continuity A-A | beep (connected inside the panel) | |
| `C2.bb` continuity B-B | beep (connected inside the panel) | |
| Chosen A and B terminal | any A / any B usable (C.2); which physical terminal was used: not recorded. Wiring **crossed**: module A -> panel "B", module B -> panel "A" | |
| `C3.ab` A-B resistance at panel port | ≈ 135 k (mains off, node not connected; meter showed "135" on the 200 kOhm range) | Ohm |
| `C3.cp` "-" to CP resistance (shared "-"?) | not done (it needs probing CP, which checklist A.2 forbids; C.3 and A.2 contradict each other, to fix after the trip) | Ohm |
| `C4.minus` "-" vs node GND, DC | 0 | V |
| `C4.a` A vs node GND, DC | 0 | V |
| `C4.b` B vs node GND, DC | 0 | V |
| `C4.ab` A-B voltage at panel | −1.26 (red on A, black on B; mains on, node not wired). Also "-" to A −0.9 V, "-" to B −2.2 V (probe placement for these two assumed red on "-", inferred) | V |
| `C4.skip` readings skipped (A.4) y/n, node GND left unconnected | n (readings taken); node GND left unconnected: y | |
| `C5.addr` address shown on the panel | 01 | |
| `D2.activity` boot silence activity on the real bus | 0 (second wired boot, `-d.log`; write-image boot also 0). The first wired boot's silence line was not captured (hidden B.16 monitor reconnected at about 25 s) | count |
| `D2a.ab_idle` (optional) A-B DC at the panel after a clean boot | not done (not recorded) | V |
| `D5.*` `mb read 200 4`, `000 2`, `242 4`: result lines | `mb read 200 4` -> OK `0001 0083 00a0 0118` (`dur_ms` 127); `mb read 000 2` -> exception 02; `mb read 242 4` -> exception 02 | |
| `D6.*` panel display anomalies when polled (e.g. WEB icon) | none: "nothing new, panel looks the same" (user), no WEB icon; 247 = 0 | |
| `D9.*` panel/fancoil behaviour with polling off > 300 s, duration | panel normal (user). Duration: **conflict**, user reports > 300 s, but the capture shows ≈ 137 (`H 1100942 STOPPED` ≈ 14:39:09 -> `H 1238171 ONLINE` ≈ 14:41:26). D.9x was done in this pause (below) | s |
| `D9.regs` 105 bit 0 / 104 bit 12 after resume | 0 (105 = `0x0000`) / 0 (104 = `0x8002`); all polled registers ok / fresh | |
| `D10.result` `mb silence 60` result line | `# silence check 60s ok, polling off: mb poll on to start`, then `H 1378613 STOPPED` (≈ 14:43:47); hands-off. The header and the silence lines are printed again after it (`-w.log` lines 865-867), probably from `mb log on` typed during the check (inferred) | |
| `D11.*` panel and fancoil normal after disconnect; "+ A B -" untouched y/n | monitor closed 14:46:49 (`Script done` line of `-w.log`); panel normal (user), after `mb poll off`, USB unplugged, mains off, A/B disconnected. Fancoil: not recorded separately. "+ A B -" untouched: not stated (to confirm). Photo after disconnect: not confirmed. Matter re-flash only with A/B disconnected (OS5): pending | |
| `E0.stats1` / `E0.stats2` `mb stats` totals >= 10 min apart (txns, timeout, bad_frame, error each) | 277, 0, 0, 0 (first `mb stats`, just after `T 205602`) / 668, 0, 0, 0 (last before arming at `t` = 520102). **[DEV]** The two snapshots are at most ≈ 5.2 min apart, and arming came ≈ 8.7 min after boot, both under the 10 min of E.0.2 / W14. The orchestrator accepted this because there were 0 bad frames | |
| `E0.rate` (timeout + bad_frame + error deltas) / txns delta | 0 / 391 = 0.0 | % |
| `E0.badframe` delta bad_frame | 0 | count |
| `E0.regs` `mb regs`: 201, 231, 233, 202, 203, 247 ok and fresh y/n | y (245 / 246 also ok) | |
| `E0.web` 247 raw / flags 1, 2, 3, 6, 7, 8 all 0 y/n; flags 4 and 5 | `0x0000`; y; flag 4 = 0, flag 5 = 0 (bit numbering FLAG n = bit n is inferred) | |
| `E0.initial` panel state and raw 201 / 231 / 233 / 008 | ON, fan high, setpoint 22.0, heating; 201 `0003`, 231 `00dc`, 233 `0003`, 008 `00dc`. `mb status`: `log: off, dropped 0` (logging was off from ≈ 205 s) | |
| `E2.arm` the `A` lines after `mb write arm` | `A 520102 ARMED 120 s budget 40`, `A 520102 RESTORE_SET 201=0003 233=0003 231=00dc`: equal to `E0.initial` y. Re-arms: `A 590702 EXTENDED 120 s left budget 40`, `A 706402 EXTENDED 120 s left budget 36` | |
| `E3.skip` | not skipped (22.5 lies within 16.0-28.0) | |
| `E7.final` raw 201 / 231 / 233 after `mb write restore` and the panel state | **E.7 not run** (`mb write restore` not used; E ended after E.5). Final state restored **by hand**: one press of the panel fan button (auto -> high). Then `mb regs`: 201 `0x0003`, 231 `0x00DC` (22.0), 233 3; panel ON, high, 22.0, heating (user) = `E0.initial`: y | |
| `E.fail` any `W ... FAIL`, `A ... LATCHED` or unexpected `A ... DISARMED` lines, with times | `W 739162 FAIL 201 write_BADFRAME failures 1/3` + `A 739162 DISARMED failure` (≈ 14:33:07); `A 942792 DISARMED health` (≈ 14:36:31, after a second arm, see below). No LATCHED | |

### Control actions (E)

Write image `fw=f5f78f5-dirty`, crossed wiring, node GND unconnected. Times ≈ 14:20:48 + `t`. Panel display: the user reported "OK" / "followed" for E.3 and for every E.5 step. The display delay and the fancoil sound for each step were not recorded.

| Wall-clock time | Command | W/A result line | Panel display | Fancoil behaviour |
|---|---|---|---|---|
| ≈ 14:29:28 | `mb write arm` | `A 520102 ARMED 120 s budget 40`; `A 520102 RESTORE_SET 201=0003 233=0003 231=00dc` | - | - |
| ≈ 14:30:39 | `mb write arm` | `A 590702 EXTENDED 120 s left budget 40` | - | - |
| ≈ 14:30:47 | `mb write sp 22.5` | `W 599532 DONE 231 00dc -> 00e1 budget 39` (PRE 126 ms, WRITE 130 ms exact echo, VERIFY 120 ms) | followed (user "OK") | not recorded |
| ≈ 14:31:26 | `mb write sp 22` | `W 638092 DONE 231 00e1 -> 00dc budget 38` | followed | not recorded |
| ≈ 14:31:37 | `mb write sp 22.5` | `W 649052 DONE 231 00dc -> 00e1 budget 37` | followed | not recorded |
| ≈ 14:31:39 | `mb write sp 22` (too early) | `W 650553 REFUSED sp pacing 3499` | - | - |
| ≈ 14:31:45 | `mb write sp 22` | `W 656652 DONE 231 00e1 -> 00dc budget 36` | followed | not recorded |
| ≈ 14:32:34 | `mb write arm` | `A 706402 EXTENDED 120 s left budget 36` | - | - |
| ≈ 14:32:44 | `mb write fan silent` | `W 716402 DONE 201 0003 -> 0001 budget 35` | followed | not recorded |
| ≈ 14:32:53 | `mb write fan night` | `W 725142 DONE 201 0001 -> 0002 budget 34` | followed | not recorded |
| ≈ 14:33:01 | `mb write fan auto` | `W 732602 DONE 201 0002 -> 0000 budget 33` | followed | not recorded |
| ≈ 14:33:07 | `mb write fan max` | PRE 201 OK `0000`; `T 738012 530 1 WRITE 201 1 BADFRAME`; `T 738642 520 1 VERIFY 201 1 BADFRAME`; `W 739162 FAIL 201 write_BADFRAME failures 1/3`; `A 739162 DISARMED failure`; then `H 741282 DEGRADED`, `H 743342 ONLINE`, `H 744202 DEGRADED`, `H 744432 ONLINE` | user first reported that the panel followed max; later stated max did **not** land (conflict, see below) | not recorded |
| ≈ 14:33:16 | `mb write arm` | `A 747867 REFUSED arm stale 201` | - | - |
| ≈ 14:33:20 | `mb write fan max` | `W 752154 REFUSED fan disarmed` | - | - |
| ≈ 14:35:02 | `mb write arm` | `A 853783 ARMED 120 s budget 40` **[DEV]** (STOP E allows a re-arm only for `mb write restore`) | - | - |
| ≈ 14:35:09 | `mb write fan auto` | `T 860135 127 1 PRE 201 1 OK 0003`; `W 860722 DONE 201 0003 -> 0000 budget 39` | not recorded | not recorded |
| ≈ 14:36:31 | (none) | `H 942792 DEGRADED`, `A 942792 DISARMED health`, `H 943012 ONLINE` | - | - |
| after ≈ 14:36:31 | `mb write disarm` | no `A` line in the capture (already disarmed) | - | - |

E ended after E.5 by the user's decision. **E.4 (standby) and E.6 (season) were not run**; they are to be tested later with the Matter image (task 021b). E.7 restore was not used, and the final state was restored by hand (above).

**Conflict about `fan max` (not resolved):** the user states that `fan max` did not land: after the FAIL, `mb regs` showed 201 = `0x0000`, and one press of the fan button (from auto) gave `0x0003`. The capture shows that the node was armed again at 853783 and `fan auto` was written. The PRE read of that write returned 201 = `0003` (high), ≈ 121 s after the FAIL, and the `mb regs` showing `0x0000` comes after that DONE. POLL lines are missing in this span (`mb log off`), so a panel press between 744 s and 860 s cannot be ruled out. Open questions for the user: who typed the second arm and `fan auto`, and was the fan button pressed before it?

### D.8 soak: `mb stats` and link counters

Note for the latency columns: `dur_ms` is the whole transaction (request + slave reply time + end-of-frame wait of about 20-30 ms), not the slave's response time. `gap_bytes` is a lower bound; `max_byte_interval_us` is approximate (includes task wake-up latency).

Read image, one boot at ≈ 13:05:38 (D.2). Counters are cumulative since boot and include the D.3-D.7 manual traffic.

| Time since D.2 (min) | txns | ok | timeout | exception | bad_frame | error | error rate % | offline entries | latency min / median / max (ms) | `max_byte_interval_us` | `gap_bytes` | `faults since boot` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | not taken (`mb status` only at ≈ 0.8 min, see link-counter log) **[DEV]** | | | | | | | | | 1046 | 0 | 0 |
| 10 | not taken **[DEV]** | | | | | | | | | | | |
| ≈ 50 (T ≈ 2996 s) | 3933 | 3918 | 0 | 11 | 4 | 0 | 0.1 | 0 | 120 / 140 / 132 (median is the upper edge of its 10 ms bucket) | 120435 (`mb status` at ≈ 50.4 min) | 529 | 0 |
| 60 | not taken **[DEV]**. POLL lines continue to `T 3907562` (≈ 65 min, the capture ends mid-line) with no TIMEOUT / BADFRAME / ERROR after `T 1360072`; the last `mb status` is at ≈ 55 min (`T` ≈ 3307 s) | | | | | | | | | 120435 | 529 | 0 |

Exception 11 = 2 boot (001 / 009) + 7 SWEEP + 2 MANUAL; bad_frame 4 = 3 POLL 000 + 1 RETRY (architect breakdown). **[DEV]** The D.8 schedule (1 / 10 / 60 min) was not followed, and no counter snapshot exists at >= 60 min with the read image, although polling ran ≈ 65 min.

Write image (separate run, counters restart at this boot ≈ 14:20:48; logging off from ≈ 205 s):

| Time since boot | txns | ok | timeout | exception | bad_frame | error | error rate % | offline entries | latency min / median / max (ms) | `max_byte_interval_us` | `gap_bytes` | `faults since boot` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ≈ 3.4 min (after `T 205602`) | 277 | 275 | 0 | 2 | 0 | 0 | 0.0 | 0 | 120 / 140 / 130 | 1047 | 0 | 0 |
| before arming (< 8.7 min) | 668 | 666 | 0 | 2 | 0 | 0 | 0.0 | 0 | 120 / 140 / 130 | 1047 | 0 | 0 |
| after E (> 15.7 min) | `mb stats` not run | | | | | | | | | 389924 | 121 | 0 |
| after D.9 `mb poll on` (> 20.6 min) | `mb stats` not run | | | | | | | | | 389924 | 198 | 0 |

BADFRAME line times (`T` lines), if any:
- Read image (`-d.log`): `T 460072 150 1 POLL 000 1 BADFRAME` (RETRY OK); `T 1225072 510 1 POLL 000 1 BADFRAME` + `T 1225682 510 1 RETRY 000 1 BADFRAME` (`H 1226192 DEGRADED`, `H 1226422 ONLINE`); `T 1360072 510 1 POLL 000 1 BADFRAME` (RETRY OK). Each came ≈ 4-5 s after the fancoil started or resumed (standby -> ON at ≈ 455.5 s, cooling -> heating at ≈ 1220.5 s, standby -> ON at ≈ 1355.5 s). The pattern is inferred.
- Write image (`-w.log`): `T 738012 530 1 WRITE 201 1 BADFRAME`, `T 738642 520 1 VERIFY 201 1 BADFRAME` (`fan max`, fan start at high speed). No POLL lines were logged after ≈ 205 s, so a POLL BADFRAME after that would not be visible.

### D.8b turnaround

| Field | Value |
|---|---|
| Pure slave turnaround (end of request to first reply start bit) | unknown, no instrument (Q-HW1) |
| Cross-check of `max_byte_interval_us` against a real reply's longest inter-byte gap | not measured (no instrument, Q-HW1) |
| `D8b.dur_min` minimum `dur_ms` of `OK` qty-1 `T` lines | 120 ms (all three captures) |
| `D8b.dur_max` maximum `dur_ms` of `OK` qty-1 `T` lines | 132 ms (`-d.log`; 130 ms in `site-2026-11-28.log` and `-w.log`). Counted by the wiki agent over 5104 OK qty-1 lines in `-d.log` |
| Turnaround at most about min `dur_ms` - 34 ms (using min / max above) | 86 / 98 ms, upper bound, derived, not measured |
| `D8b.small` any `OK` qty-1 `dur_ms` < about 36 ms y/n | n |

### Panel actions (D.7)

Read image, `-d.log`. Time ≈ 13:05:38 + `t` of the first poll that showed the change (keypress at most ≈ 5 s earlier; keypresses not timed).

| Wall-clock time | Action | Registers changed | Old -> new |
|---|---|---|---|
| ≈ 13:13:13 | standby -> ON (panel left in standby after C.5) | 104, 201 | 104 `8802` -> `8002` (bit 11), 201 `0083` -> `0003` (bit 7) |
| ≈ 13:15:54 | setpoint up, one press (panel 22.5) | 231, 008 | `00dc` -> `00e1` (231 at 615992, 008 at 620302) |
| ≈ 13:18:23 | setpoint down, one press (panel 22.0) | 008, 231 | `00e1` -> `00dc` |
| ≈ 13:19:29 | fan button: high -> low | 201 | `0003` -> `0001` |
| ≈ 13:20:24 | fan button: low -> auto | 201 | `0001` -> `0000` |
| ≈ 13:21:09 | fan button: auto -> high | 201 | `0000` -> `0003` |
| ≈ 13:22:04 | night mode (another control than the fan button; which one: not stated) | 201 | `0003` -> `0002` |
| ≈ 13:22:59 | night cleared (control not stated) | 201 | `0002` -> `0000` |
| ≈ 13:23:44 | fan -> high | 201 | `0000` -> `0003` |
| ≈ 13:24:49 | season heating -> cooling | 233, 104 | 233 `0003` -> `0005`; 104 `8002` -> `8000` (bit 1) at 1155512 |
| ≈ 13:25:59 | season cooling -> heating | 104, 233 | 104 `8000` -> `8002` at 1220522; 233 `0005` -> `0003` at 1221212. Time in cooling ≈ 65-75 s per capture vs user estimate ≈ 1.5-2 min (discrepancy) |
| ≈ 13:27:44 | ON -> standby | 104, 201 | 104 `8002` -> `8802`, 201 `0003` -> `0083` |
| ≈ 13:28:14 | standby -> ON | 104, 201 | 104 `8802` -> `8002`, 201 `0083` -> `0003` |

End state of D.7: ON, heating, fan high, 22.0 (= start state).

D.9x panel actions (write image, polling off, no poll lines): standby, wait 20 s, ON, wait 30 s, all within the pause ≈ 14:39:09-14:41:26. The orchestrator assumed these were done per the procedure and the user did not object; exact times not recorded.

### Link-counter log (D.8a, B.4)

| Time | `max_byte_interval_us` (us) | `gap_bytes` | `faults since boot` | Note |
|---|---|---|---|---|
| 2026-11-27 bench, B.4.3 | 0 | 0 | 0 | A/B open |
| 2026-11-28 B.16 (A/B open) | 0 | 0 | 0 | RO direct, 20 kOhm removed |
| read image T ≈ 46 s (≈ 13:06:24) | 1046 | 0 | 0 | about one character time at 9600 8N1 (approximate) |
| read image T ≈ 3021 s (≈ 13:56) to ≈ 3307 s (≈ 14:00:45), 8 identical `mb status` | 120435 | 529 | 0 | >= 3 counting events (at most ≈ 256 per event); the 120 ms interval most likely sits inside one 510 ms bad frame (architect, inferred) |
| write image T ≈ 81 s / ≈ 136 s and the E.0 `mb status` lines | 1045 / 1047 | 0 | 0 | |
| write image after E (`t` > 943 s) | 389924 | 121 | 0 | first `mb status` after the `fan max` FAIL and the second `fan auto` / health disarm; at which event the bytes came is unknown |
| write image after D.9 `mb poll on` (`t` > 1238 s) | 389924 | 198 | 0 | **D.9x: +77 bytes arrived while the node sent nothing** (fact): the bursts are not caused by our polling. Source (panel / fancoil TX vs switching noise at operation start) undetermined (inferred) |

`gap_bytes` is a lower bound (bytes the driver dropped are not counted). `max_byte_interval_us` is approximate (it includes wake-up latency) (014 M3).

## Exit items 1-11

| # | Question | Answer (value / OK / unknown + reason) | Verified by user (items 1, 2, 7, 8, 9, 10, 11) |
|---|---|---|---|
| 1 | Panel slave address (on the panel `C5.addr`; by a bus reply) | 01 on the panel; FC03 replies at address 1 (D.2, D.3; 200 ADR reads 1) | y (C.5 read by the user) |
| 2 | A/B polarity: valid replies at 9600 8N1 (swapped y/n) | OK; swapped **y** (module A -> panel "B", module B -> panel "A") | y |
| 3 | Silence check saw no foreign traffic (boot and `mb silence 60`) | boot: activity 0 (read and write image); D.10 `mb silence 60` ok. Caveat: bytes do arrive between transactions at fancoil start, also with polling off (D.9x, +77 `gap_bytes`); origin open | n/a |
| 4 | Every documented register: OK + raw/scaled, exception + code, or timeout | OK: 000, 008, 104*, 105, 200, 201, 202, 203, 209, 210*-215*, 218*, 219*, 221, 222, 231, 233, 242, 245, 246, 247. Exception 02: 001*, 009*, 015*, 230, 234, 243*, 244*. No timeout, no bad frame. Values: wiki `concepts/register-map.md` "First live values"; `mb regs` output in `-d.log` | n/a |
| 5 | FC03 qty > 1 works | yes over a fully supported range (200 qty 4); any unsupported register in the range -> exception 02 for the whole request | n/a |
| 6 | Response time as whole-transaction `dur_ms` min / median / max over >= 1000 txns; derived turnaround upper bound (D.8b); pure turnaround | `mb stats` over 3933 txns: 120 / 140 (bucket upper edge) / 132 ms; OK qty-1 `T` lines 120-132 ms; turnaround <= ≈ 86-98 ms (upper bound, derived, not measured); pure turnaround unknown, no instrument (Q-HW1). Writes (FC06) ≈ 130 ms per transaction | n/a |
| 7 | >= 1 h polling, error rate < 1 %, no panel anomaly | read image: 0.1 % over 3933 txns at ≈ 50 min, offline 0, timeout 0; polling ran ≈ 65 min but there is **no counter snapshot at >= 60 min** **[DEV]**; write image: 0.0 % over 668 txns at E.0. 4 BADFRAMEs at fancoil start (recorded, not a STOP). Conditions: MAX485-M + R7 at 3.3 V, node GND floating. Panel normal (user) | y (panel normal) |
| 8 | Keypress correlation 231/008, 201 bits 0-2, 233, 201 bit 7 | OK: 231 and 008 follow the setpoint (0.5 °C steps); 201 bits 0-2: 0 auto, 1 low, 2 night, 3 high (fan button cycles high -> low -> auto only); 233: 3 heating, 5 cooling (0 not seen), 104 bit 1 cleared in cooling; 201 bit 7 = standby (104 bit 11 follows), both directions | y |
| 9 | Panel shows anything when polled | no: nothing new on the display, no WEB icon | y |
| 10 | Panel behaviour when polling stops > 300 s and resumes | panel normal during the pause and after resume; 105 bit 0 = 0, 104 bit 12 = 0 after resume. **Conflict:** the user reports > 300 s, the capture shows ≈ 137 s | y (panel normal; duration conflicting) |
| 11 | A-A/B-B continuity, A-B resistance, "-" vs node GND, U1/supply/RO level, "-" shared with CP | A-A, B-B continuous; A-B ≈ 135 kOhm (no panel termination, inferred); "-" / A / B vs node GND 0 V each (node floating, inferred), panel A-B −1.26 V idle; module MAX485-M, U1 illegible, VCC 3.3 V, R7 fitted, single 10 kOhm DE pull-down, RO direct (20 kOhm removed); RO level: bench 3.3 V in the latched state (2026-11-27), not measured on site; "-" shared with CP: **unknown, not measured** (C3.cp, A.2 forbids CP) | y (measurements by the user) |

Termination decision (C.3) and result by error rate: panel A-B ≈ 135 kOhm, so only R7 (120 Ohm) at the node end, with no separate 120 Ohm (OS1 rule). Error rate 0.1 % (read image, all 4 bad frames at fancoil start) and 0.0 % (write image at E.0); no termination change was needed.

## Deviations (summary)

- Write image flashed on site **with A/B connected** (A.6, amended W4); no effect observed.
- B.W run **with A/B connected** (W4 procedure said A/B open); B.W.2 replaced by the D.2 re-check; B.W.4 / B.W.5 only partly visible in the capture.
- E.0: armed ≈ 8.7 min after boot (W14 asks >= 10 min); the two E.0 `mb stats` are at most ≈ 5.2 min apart.
- Order: E (write image) ran **before** D.9 / D.10; checklist E says after D.10, and E.0.1 requires D.1-D.10 done.
- E ended after E.5 (user decision, after the `fan max` FAIL); E.4, E.6 and E.7 not run; re-arm after the FAIL used for `fan auto` instead of `mb write restore`; final state restored by hand on the panel.
- Logging off (`mb log off`) from ≈ 205 s of the write-image run: no POLL lines for E, D.9, D.9x, D.10; E.0.5 / E.9 `dropped` stayed 0 with log off.
- D.8 with the read image: 1 / 10 / 60 min snapshots not taken; last counter snapshot at ≈ 50 min (`mb stats`) / ≈ 55 min (`mb status`), although polling ran ≈ 65 min.
- D.9: pause ≈ 137 s in the capture (user: > 300 s).
- External 20 kOhm RO pull-up removed on site (OS4); RX diode removed as planned.
- Node GND not connected to panel "-" for the whole run.
- First wired boot: silence-check line not captured (hidden monitor); reopening the monitor reset the board (one extra boot window, allowed by A.6).

## Unexpected observations

- Bursts on the RX line at fancoil start or resume: 4 BADFRAMEs on reg 000 (read image), the `fan max` WRITE / VERIFY BADFRAMEs, and `gap_bytes` 529 (read) / 121 -> 198 (write). D.9x shows that bytes arrive without any request from the node. Whether the panel or fancoil transmits, or this is switching noise / common-mode with node GND floating, is undetermined. This gates production writes (PR13) and is the input for a verify-after-settle policy (021b).
- 104 bit 15 reads 1 where the manual prints "0" (conflict).
- Unstarred 230 / 234 answer with exception 02, while starred 104, 210-215, 218, 219 answer (conflict with the manual's star marking).
- 218 LLO 30.0 > 219 LHI 20.0 (both the printed defaults).
- 242 OS1 reads `ffec` = −2.0 K (firmware treats it as signed).
- Night mode (201 = 2) is not in the fan-button cycle, but it can be set via another panel control and via FC06.
- 201 = `0003` in the PRE read of the second `fan auto`, ≈ 121 s after the failed `fan max` (conflict with the user's statement, above).
- `script` writes the capture in 4 KB blocks, so the file lags the screen by 1-2 min.
- idf_monitor "Checksum mismatch between flashed and built applications" at B.16 (`firmware/build` rebuilt after flashing; harmless, nothing flashed).
- Console-init race (boot header cut to `# dmt-`) seen with the read image; fixed in the write image (header and the silence-check start line printed at boot).

## Open points for the user before copying to raw

1. `fan max`: who typed the second `mb write arm` + `mb write fan auto` (≈ 14:35), and was the fan button pressed between ≈ 14:33 and ≈ 14:35?
2. D.9 duration: the capture shows ≈ 137 s with polling off; was there another, longer pause that is not in the capture?
3. D.9x: please confirm that standby, 20 s, ON, 30 s were done in that pause.
4. D.11: confirm "+ A B -" untouched, the fancoil normal after disconnect, and whether a photo was taken (file name).
5. C.1 photo file names; which physical A and B terminals were used; laptop on charger or on battery during the run.
6. B.W.4 / B.W.5: were the other three disarmed refusals and the other four syntax cases typed (they are not in the capture)?

## Finish

Save the filled log and the complete serial output to `Knowledgebase/raw/` (e.g. `raw/phase1-probe-<date>.md`, `raw/phase1-probe-<date>.log`) and ask `wiki-keeper` to run /capture. The `.log` can be copied to `firmware/test/fixtures/probe-<date>-capture.log` (011).
