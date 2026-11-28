# 022 Production install and acceptance checklist (document)

Status: **spec written 2026-11-28 by the architect, not approved.** User decisions I1-I5 below are pending. This spec implements PR10, PR11, PR13 and PR14 (user, 2026-11-28, wiki `concepts/firmware-architecture` s6). Gate: none (docs, PR14 "022 right after approval").

The console strings come from specs 020, 021a and 021b. They are written now from those specs, and a short **re-sync pass** after 021b is committed makes every quoted string match the implementation exactly (the same rule as 019b docs, I13).

Depends on: nothing for the first draft; 020/021b for the re-sync. Model: **haiku**. The text below fixes the structure, the rules and the pass criteria, so this is mechanical writing, not design. Review: no `firmware-reviewer` (docs only, S3). The orchestrator checks the strings in the re-sync.

## Goal
One operator document for the user, used on the bench and on site. It covers:
- flashing the production image (or the read-only fallback);
- the site install with the as-run wiring;
- commissioning into Home Assistant;
- the read checks;
- the first Matter control tests: this is the hardware acceptance of 021b, including the items never tested (standby, season);
- a 24 h soak;
- fallback and rollback;
- the exit item 10 re-check.

Plus a log template.

## Files allowed to change
- New: `docs/production/install-checklist.md`, `docs/production/install-log-template.md`.
- Nothing else. `docs/phase1-probe/**` is referenced, not edited.

## Wiki pages relied on
- `concepts/firmware-architecture`:
  - s4 wiring, D8, OS2, GPIO;
  - s5 mapping, Commissioning;
  - s6 OS1-OS6, PR1-PR14, W12;
  - s7 C.1-C.5, D.1/D.2, D.9/D.9x, E;
  - s8 open items: GND, Wi-Fi, 000 vs display, D.9 duration.
- `concepts/bus-topology` (on-site measurements).
- `entities/max485`, `entities/ekwhctrl1`.
- `docs/phase1-probe/checklist.md` (sections A and B.16, reused by reference).
- Specs 020 (E1-E7), 021a (MW12 log lines), 021b (B1-B4, untested-items table).

## Document structure (normative content; wording free, clear and short)
**Header**
- Two variants:
  - **W** = production image (`firmware/matter/build/`, header ` writes=matter`);
  - **R** = read-only fallback (`build_ro/`, `write: compiled out`).
- Tags: `[TRANSMITS]` on every step that powers the node with A/B wired; `[FC06]` on every step that can write.
- Hard rules, copied from RESUME/OS1-OS6:
  - never touch "+ A B -" or CP;
  - (dis)connect A/B only with the node unpowered and mains off;
  - no flashing, BOOT or held RST with A/B wired;
  - opening the serial monitor resets the chip: one boot window, allowed, as in phase 1;
  - **the SIM image never runs with A/B wired** (OS5);
  - stop rules are listed per section.

**P. Bench preparation** (A/B open, nothing on the bus)
1. Build the production image, `build_ro/` and the phase-1 read image (`firmware/build/`, for rollback). Record the three `fw=` hashes.
2. `idf.py erase-flash` (I2), then flash the production image.
3. Run the 021b bench checks B1-B3 and the 020 checks E1-E4:
   - header and log lines;
   - OFFLINE with A/B open;
   - a rejected HA/chip-tool write;
   - DE about 0 V;
   - stack >= 1024 B.
4. Record the QR / manual pairing code lines from the console (test DAC, PR11).
5. Remove the old phase-2a device from HA (I2).
6. Pack:
   - node and module (wiring unchanged from the site run);
   - USB supply (I4) and cable;
   - laptop with IDF and the three images (P.1);
   - multimeter;
   - phone with the HA app.

**S. Site install**
1. Wi-Fi at the panel: phone signal strength on the target SSID. Record dBm. Below about -70 dBm *(external rule of thumb)*: record and decide with the user before going on. HA must be reachable on that network (open question Q1).
2. Mains off, node unpowered. Wire as run on 2026-11-28 (PR10), and photograph it:
   - **crossed**: module A -> panel "B", module B -> panel "A" (any A/B terminal, C.2);
   - **node GND not connected** (I1);
   - MAX485-M VCC from the 3V3 pin, R7 fitted, no separate 120 Ω;
   - RO direct to GPIO4, single 10 kΩ DE pull-down.
3. **[TRANSMITS]** Mains on, then power the node and open the console. Expect:
   - the header (` writes=matter` or none);
   - `dmt-matter source=bus writes=...`;
   - `# silence ok, polling on`;
   - `H ... ONLINE`.
   - Latch rule OS3: `activity` 1-7 -> power-cycle, at most 2 retries. `activity` >= 8 or a 3rd latch -> abort: unplug, mains off, disconnect.
4. Read check (= 020 E7):
   - `mb regs`: 000, 008, 104, 105, 201, 202, 203, 231, 233, 245, 246, 247 `ok fresh`; 001/009 unsupported;
   - OK qty-1 POLL `T` lines have `dur_ms` 115-140 (the 20 ms window works; phase 1 was 120-132);
   - `mb status`: faults 0, record `gap_bytes`;
   - `map show` matches the panel (setpoint, Heat/Cool/Off, fan);
   - stack >= 1024 B.

   STOP: OFFLINE, BADFRAME rate > 1 % over 5 min, or a panel anomaly -> `mb poll off`, then go to F.

**C. Commissioning (PR11)**
1. HA app: add a Matter device, scan the P.4 code, near the panel (BLE). Record the result.
2. HA shows the thermostat (LocalTemperature, setpoint, mode) and a fan entity. Record how the fan appears *(external)*.
3. Compare LocalTemperature with the panel's displayed room temperature, if the panel shows one. Record the difference: 242 OS1 = -2.0 K is an open item (PR2), so do not correct anything.

**R. Read acceptance** (both variants)
1. On the panel: setpoint +0.5 and back, fan button (high -> low -> auto -> high), standby on/off. HA follows each within about 10 s. Record each.
2. **Exit item 10 re-check** (s8 D.9 conflict):
   - `mb poll off`; wait until `H ... STOPPED` -> `mb poll on` -> `H ... ONLINE` spans **>= 300000 ms** by the H timestamps;
   - the panel stays normal;
   - HA LocalTemperature becomes unknown within about 15-20 s;
   - after `mb poll on`: 104 bit 12 = 0, 105 bit 0 = 0, values back;
   - record any `G` line printed after `mb poll on`.

**W. Control tests** (variant W only; **[FC06]**; acceptance of 021b and the PR13 gate step 3)
- **W.0 Gate:**
  - R passed;
  - health ONLINE;
  - `mb status` `write: matter, failures 0/3, ... pending none`;
  - the user stands at the panel and can restore setpoint, mode, fan and season by hand;
  - record the initial raw 201/231/233/008 and the panel state.
- Every step is made from HA. Wait for its final W line (`DONE`, `LANDED`, `SKIP`, `DROP`, `REJECT`, `SUPERSEDED` or `FAIL`), at most 60 s, and keep >= 20 s between steps. Record the W/T lines, the panel and the fancoil behaviour.
1. W.1 Setpoint +0.5 °C, then back: `INTENT sp`, `DONE 231` (or `SETTLE` + `LANDED`). The panel shows it.
2. W.2 (optional) chip-tool SetpointRaiseLower +0.5 °C: same lines.
3. W.3 Limit edge: set the max limit (today 28.0): DONE. Then above it (28.5, if HA offers it): `rejected external write`, no `T ... WRITE`. Restore.
4. W.4 **SystemMode Off** (first standby write on hardware): `DONE 201` with bit 7 set; the panel and fancoil go to standby (watch up to 60 s); HA fan shows Off.
5. W.5 **Off -> Heat**: `DONE 201` (bit 7 cleared; 233 already 3, so no 233 write).
   - Expect a G line or a short DEGRADED about 4-6 s later (operation start).
   - A `SETTLE` + `LANDED` is a pass.
6. W.6 **Season Cool** (first 233 write; W12 rule: at most 60 s, the user knows the effect): `DONE 233 0003 -> 0005`. Then **Heat** again: `DONE 233 0005 -> 0003`.
7. W.7 **Fan** Low, High, Auto, each after the previous final line: DONE/LANDED. The `fan max` case of E.5 is now High. A FAIL here is recorded, not a STOP, unless it is the second FAIL.
8. W.8 (optional) Local change wins: change the setpoint in HA, then press the panel setpoint key within 2 s. Expect `DROP 231 local` and HA showing the panel value.
9. W.9 Final:
   - panel and raw values equal W.0;
   - `mb status` `failures 0/3`;
   - record `mb stats` (kinds `write`, `verify`).
- **Pass:** every step ends DONE, LANDED, SKIP or (W.8) DROP; the panel is normal; no LATCHED.
- **FAIL handling:**
  - first FAIL: record it, check the panel, restore by hand, continue;
  - second FAIL, `A ... LATCHED`, or a panel anomaly: `mb poll off`, restore by hand, then F.1 (read-only fallback) on this visit.

**K. 24 h soak** (both variants; the PR13 gate step 4 for W)
1. K.0: `mb stats` + `mb status` at the start.
2. K.1: the same at >= 24 h. The laptop stays connected and capturing (I3). Otherwise take K.1 at the next visit and add the HA history.
3. Pass:
   - Δ(timeout + bad_frame + error) / Δtxns < 1 %;
   - Δoffline_entries = 0;
   - no `A ... LATCHED`;
   - panel normal (user);
   - HA shows no unavailability > 15 min;
   - stack >= 1024 B.
4. Record: the G line count and times (bursts at operation starts are expected, D.9x), and any FAIL lines.

**F. Fallback and rollback** (each: `mb poll off`, unplug the node, mains off, disconnect A/B; flash only then; reconnect per S.2)
1. F.1 **Read-only fallback:** flash `build_ro/` without erase (fabrics kept), then S.3, S.4, R.1. Matter stays as a read-only mirror.
2. F.2 **Rollback to the phase-1 probe read image** (`firmware/build/`, per `firmware/README.md`). Matter is off. A later Matter flash needs erase + commissioning again.
3. F.3 **Physical fallback:** leave A/B disconnected. The panel works alone (D.11).

**L. Log template** (`install-log-template.md`): one row per item above, IDs as `P.n`, `S.n`, `C.n`, `R.n`, `W.n`, `K.n`, `F.n`. Plus:
- a "Control actions (W)" table: wall-clock time | HA action | W/T lines | panel | fancoil;
- the three `fw=` hashes;
- the Wi-Fi dBm;
- the photo file names.

## Acceptance checks
1. Both files exist and contain sections P, S, C, R, W, K, F (checklist) and L (template).
2. Every console string quoted matches specs 020, 021a MW12 and 021b. After the re-sync it matches the implementation (orchestrator grep against the sources).
3. Every hard rule of the header and the OS3 latch rule are present. Every bus-powered step carries `[TRANSMITS]`, every write step `[FC06]`.
4. The untested items of 021b (standby W.4/W.5, season W.6) are marked "first time on hardware".
5. No instruction touches "+ A B -" or CP, or flashes with A/B wired.

## Out of scope
- Any firmware change.
- MAX3485 swap and enclosure (later, PR10).
- Node GND experiments (I1).
- SmartThings, Apple, Google (PR11: later or uncertain).
- Scheduling.
- Editing the phase-1 checklist (its C.3/A.2 inconsistency stays a separate item).

## Decisions for the user (batched; recommended default first)
- **I1. Node GND.** **Recommended: leave it unconnected,** as on 2026-11-28: 0.1 % errors, D.9x bursts with polling off. Connecting it now would change a variable during the acceptance. Revisit only if K fails, using the A.3 measurement first.
- **I2. Commissioning.** **Recommended:** erase-flash on the bench, remove the old 2a device from HA, commission fresh on site. The endpoint set changes (EP2 is new), and this also covers the pending factory-reset path.
  - Alternative: flash without erase and keep the 2a fabrics. HA may then need a re-interview *(external)*.
- **I3. Soak evidence.** **Recommended:** leave the laptop capturing for 24 h. Fallback: K.1 at the next visit + HA history.
- **I4. Power on site.** **Recommended:** a USB 5 V wall supply on the same board connector as on 2026-11-28 (the CH343 UART port), so the console stays usable. The supply type is not in the wiki; the user picks it.
- **I5. Install variant.**
  - **Recommended: W in one visit (PR14).** Use R (020 alone) only if the trip happens before 021b is accepted. R then needs one more flash on a later visit.
- Open questions:
  - **Q1** Is the HA instance (with `python-matter-server`) on the site's network?
  - **Q2** Does the panel display the room temperature, so that C.3 can compare it?
