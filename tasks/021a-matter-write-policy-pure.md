# 021a Matter write policy, pure: intents, caps, verify-after-settle, inverse mapping, fake-slave tests

Status: **spec written 2026-11-28 by the architect, not approved.** User decisions V1-V9 below are pending; the orchestrator batches them with 020 (S5). This spec implements PR2-PR7 of the combined 2b+3 plan (user, 2026-11-28, wiki `concepts/firmware-architecture` s6) plus the verify-after-settle rule (s8 open item, a user decision here: V1).

Gate: open. The site logs are in `raw/` and their facts are in the wiki. The E results are partial (E.3 PASS; E.5 fan modes landed, `fan max` undetermined; E.4/E.6 not run). This task is host-only and sends nothing, so the untested items are carried to 021b and 022.

Depends on 019a (`write_guard`, FC06 codec, fake slave) and 011. It runs **in parallel with 020**: part A needs nothing from 020; part B uses the `MAP_FANMODE_*` constants fixed in 020 Design 8. Model: **sonnet**, because this is safety logic with many interacting timers and rules. After the task: `build-verifier`. The full `firmware-reviewer` review is done together with 021b (S3: the write path is bus-touching, but this part sends no frame and is reviewed with its glue).

## Goal
A pure, host-tested **Matter write policy**. It turns Matter intents (setpoint, SystemMode, fan) into guarded FC06 sequences on the bus:
- no arming;
- D22 debounce and caps;
- at least 15 s between FC06 frames (V2);
- **no FC06 resend**;
- verify-after-settle (V1);
- local change wins (PR7);
- latch after 3 failures (V3).

Plus the **inverse mapping** from Matter attribute values to intents. Nothing here touches IDF or hardware. 021b wires it into `bus_task` and the Matter PRE_UPDATE path.

## Files allowed to change
**Part A** (`firmware/components`, `firmware/test`):
- New:
  - `components/write_guard/include/write_guard_matter.h`;
  - `src/write_guard_matter.c`, `src/wgm_format.c`;
  - `test_host/test_write_guard_matter.c`;
  - `firmware/test/host/main/test_e2e_matter_write.c`.
- Edited:
  - `components/write_guard/CMakeLists.txt`: the new sources compile if `CONFIG_DMT_MATTER_WRITE` (defined later by 021b) or `IDF_TARGET STREQUAL "linux"`. The console sources keep their condition. So the phase-1 write ELF is unchanged.
  - `firmware/test/host/main/{fake_slave.c, fake_slave.h, CMakeLists.txt}`: additive only (bursts, scheduled panel changes).
- `write_guard.c`, `wg_format.c` and `write_guard.h` (the console policy, accepted on hardware) stay **unchanged**. A pure move of shared helpers (limits, 247 flags, freshness) into a new internal `src/wg_common.c/.h` is allowed only if the 019 host tests pass unchanged. Say whether you did it.

**Part B** (`firmware/matter`):
- New: `components/mapping/include/mapping_inverse.h`, `src/mapping_inverse.c`, `test/host/main/test_mapping_inverse.c`.
- Edited: `components/mapping/CMakeLists.txt` (source + `REQUIRES write_guard` for the intent types, header-only on target), `test/host/main/CMakeLists.txt`. Both are one-line additions; rebase on 020 if it landed first.

**Not allowed:**
- `rs485_port`, `mb_link`, `mb_rtu`, `bus_task`, `poll_sched` (read-only use), `daikin_regs`, `reg_model`;
- `firmware/main/**`, `firmware/tools/**`;
- everything in `firmware/matter/` except part B;
- lock files, `managed_components`, `docs/**`, `Knowledgebase/**`.

## Wiki pages relied on
- `concepts/firmware-architecture`:
  - s3 "Writes (P3 only)" (D9, D18, D22, the clamp), "Phase-1 write image" rules A6;
  - s5 EP1/EP2 as amended by PR2-PR8;
  - s6 PR2-PR7, W5/W7/W9;
  - s7 "On-site D.8 read-image result", "On-site write image", "On-site after E" (D.9x);
  - s8 verify-after-settle, PR13, E.4/E.6 untested.
- `concepts/register-map` ("FC06 writes", "Production use", 231 Note 2).
- `concepts/flag-registers` (201 bits 0-2 / 4 / 7, 3/5/6 undocumented, 8-15 reserved; "Fan writes").
- `concepts/web-restriction-flags`.
- Specs 019 (WR1-WR11, A1-A10) and 020 (Design 8 constants).

## Burst facts the timing rests on (observed unless marked)
- **D.8, read image.** 4 BADFRAMEs on 000, each about 4-5 s after the fancoil starts or resumes. RETRY 250-600 ms later was OK twice. Once the RETRY also failed: DEGRADED -> ONLINE within about 1.2 s.
- **E.5.** `fan auto` WRITE/VERIFY OK at 732.2-732.5 s. The next FC06 (`fan max`) at 738.0 s, 5.8 s later, got BADFRAME on both WRITE and VERIFY. Health flapped until 744.4 s. So the line was disturbed from about 5.8 s to about 12.2 s after the triggering write (write capture `phase1-probe-2026-11-28-c-write-image.log` lines 674-687). The 5 s console pacing put the second write right into the burst that the first one probably triggered *(inferred)*.
- **D.9x.** 77 bytes arrived with polling off across a standby -> ON. The bursts are **not caused by our requests** (fact). Their source is open.
- Consequence *(inferred)*: a write that starts or speeds up the fan can be followed, about 4-6 s later, by a burst of up to about 6.5 s. A WRITE BADFRAME does not mean the write was lost.

## Policy rules (normative; all host-tested)
Constants live in `write_guard_matter.h`, not in Kconfig. The defaults follow V1-V3:
```
WGM_DEBOUNCE_MS 2000      WGM_FC06_SPACING_MS 15000   WGM_SETTLE_MS 15000
WGM_SETTLE_READS 3        WGM_SETTLE_STEP_MS 5000     WGM_CAP_HOUR 60   WGM_CAP_DAY 500
WGM_MAX_FAILURES 3        WGM_INTENT_EXPIRY_MS 60000
```
- **MW1. Intents.** `{SP, raw tenths}`, `{MODE, OFF|HEAT|COOL}`, `{FAN, AUTO|LOW|HIGH}`.
  - SP values are multiples of 5 raw. Part B rounds; the policy rejects other values as invalid with no event.
  - There is no arming and no budget (PR6).
- **MW2. Check** (`write_guard_matter_check`). It is const and pure on a model + status + health. 021b calls it in PRE_UPDATE, and `write_guard_matter_intent` re-runs it in `bus_task`. Reject reasons:
  - `health` (not ONLINE, PR8);
  - `latched`;
  - `web_flag <n>`: 247 flags 1, 2, 3, 6, 7 or 8 set (W9 reuse, V8);
  - `stale <reg>`:
    - SP needs 231, 202, 203, 247 fresh OK, plus 245/246 if 247 bit 5;
    - MODE needs 201, 233 (and 104 if 233 = 0);
    - FAN needs 201;
  - `limit <lo>-<hi>` (raw): SP outside [202, 203] ∩ [245, 246 if 247 bit 5] ∩ [50, 400]. With 247 bit 4, 50 and 400 are refused too (WR7 reading, *inferred*). Never clamped (PR5);
  - `undefined_mode`: 201 bits 0-2 = 4-7, for every FAN intent and for a MODE intent with a 201 op;
  - `standby`: FAN while 201 bit 7 = 1 (B5 in 020);
  - `cap_hour`, `cap_day`.

  An intent equal to the current state is **accepted** and ends as SKIP (no FC06).
- **MW3. Pending slots, newest wins** (PR7, V9).
  - One slot per target (SP, MODE, FAN). A new intent for a filled slot replaces the value and restarts the 2 s debounce.
  - The **baseline** is captured from the model when the slot is first filled: 231 for SP; 201 bit 7 + 233 for MODE; 201 bits 0-2 for FAN.
  - A slot runs once its debounce has passed and MW5 allows an FC06.
  - Several due slots run in the order they were first filled.
  - A slot not started within 60 s of its first fill ends `REJECT expired`.
- **MW4. Ops per intent** (PR2-PR4, D9). Each op is PRE -> (WRITE -> VERIFY [-> SETTLE]). The masks are those of `daikin_regs_write_mask`, narrowed:
  - SP: 231, mask 0xFFFF, target = value.
  - MODE OFF: 201, mask 0x0080, target 0x0080.
  - MODE HEAT/COOL: `t233` = 3 (Heat) / 5 (Cool).
    - **op1** 233 := `t233` only if 233 != `t233`. When 233 = 0 (seasonal auto), op1 runs only if the D15-derived current mode differs from the request (V6). 233 = 0 is never written.
    - **op2** 201 bit 7 := 0, only if bit 7 = 1.
    - op2 starts only after op1 ends DONE or SKIP. Otherwise the intent ends with op1's outcome.
  - FAN: 201, mask 0x0007, target 000 (AUTO), 001 (LOW), 011 (HIGH). LOW while bits 0-2 = 010 (night) is **SKIP** (PR3).
  - PRE: one FC03 qty 1. Then:
    - for 201 ops, `undefined_mode` if bits 0-2 = 4-7;
    - **local-change check**: the masked target field from PRE != baseline gives `DROP local` with no FC06;
    - new = `(pre & ~mask) | (target & mask)`; new == pre gives SKIP.
  - A PRE that is not OK gives `ABORTED pre_<RES>`. Nothing was sent, so it is **not counted** (V4).
- **MW5. FC06 pacing and caps (V2, D22).**
  - The next WRITE starts at least **15000 ms** after the previous WRITE's start, across all registers.
  - No WRITE while any op is in SETTLE.
  - The transaction gap (>= 100 ms, poll_sched) applies to every transaction.
  - Hour and day counters count FC06 frames at send. They use fixed buckets of the monotonic clock, `floor(now / 3600000)` and `floor(now / 86400000)`, reset on change (V7).
  - D22's "1 write / 5 s / register" is covered by the 15 s rule.
- **MW6. Verify-after-settle (V1).** After a sent FC06, the **immediate VERIFY** always runs: one FC03, no retry.
  - WRITE echo OK and VERIFY OK and masked value == target: **DONE**.
  - WRITE answered with an **exception**: **FAIL write_EXC <code>**, counted, no settle (V5). The immediate VERIFY still refreshes the model.
  - Anything else (echo BADFRAME/TIMEOUT, VERIFY not OK, mismatch): **SETTLE**.
    - Up to 3 VERIFY reads at WRITE start + 15000, + 20000 and + 25000 ms, each one FC03 with no retry. Polls continue between them.
    - The first OK read decides:
      - masked == target: **LANDED**;
      - masked == pre field: **FAIL not_landed**, counted;
      - any other value: **SUPERSEDED** (a local change won, D5), not counted.
    - No OK read: **FAIL unverified**, counted.
  - **FC06 is never resent**, whatever the outcome (PR6/W7). The Matter attribute follows the bus value (D5, 021b).
- **MW7. TX permission** (A6 analog).
  - PRE and WRITE start only while health is ONLINE, not latched, and MW5 allows.
  - While DEGRADED, a due slot **waits** (MW3 expiry still runs).
  - VERIFY reads (immediate and settle) also run in DEGRADED/OFFLINE. They **never run in STOPPED/LATCHED**: `verify_lost` = FAIL unverified, counted.
  - PRE records the slave address. WRITE/VERIFY go only to it; if the address changed: ABORTED / verify_lost.
- **MW8. Bus events** (`write_guard_matter_bus_event`: POLL_OFF, SILENCE, ADDR, LATCHED, LINK). 021b calls it before the action takes effect. It:
  - ends every pending slot with `REJECT health`;
  - ends an op before its WRITE with ABORTED;
  - ends a settling op with `verify_lost`.

  MW7 must hold even if the hook is not called (STOPPED/LATCHED seen in the step).
- **MW9. Failures and latch (V3).**
  - Counted: `not_landed`, `unverified`/`verify_lost`, `write_EXC`.
  - 3 **consecutive** counted failures latch Matter writes until reboot. A DONE/LANDED resets the counter. Reads continue.
  - Latching ends all pending slots.
- **MW10. Model.** PRE, VERIFY and settle-read OK results update `reg_model` (`set_ok`), as 019. Failures do not touch it.
- **MW11. Status for 021b** (`wgm_status_t`): latched, consecutive failures, hour/day counts, per target (pending, `outcome_seq` incremented at every final outcome, `last_outcome`), any-settling flag.
- **MW12. Log lines.** Printed whatever `mb log` is. Registers `%03u`, values 4-digit lowercase hex, `t` in ms, no trailing newline:
  ```
  W <t> INTENT sp <raw>|mode off|heat|cool|fan auto|low|high
  W <t> REJECT <sp|mode|fan> <health|latched|web_flag <n>|stale <reg>|limit <lo>-<hi>|undefined_mode|standby|cap_hour|cap_day|expired>
  W <t> DROP <reg> local <hhhh>
  W <t> SKIP <reg> unchanged <hhhh>
  W <t> ABORTED <reg> <pre_<RES>|addr|health>
  W <t> DONE <reg> <old> -> <new> hour <n> day <n>
  W <t> SETTLE <reg> <write_<RES>|verify_<RES>|mismatch <hhhh>>
  W <t> LANDED <reg> <hhhh> after <ms>
  W <t> SUPERSEDED <reg> <hhhh>
  W <t> FAIL <reg> <not_landed <hhhh>|unverified|write_EXC <code>> failures <k>/3
  A <t> LATCHED failures 3
  ```
  The PRE/WRITE/VERIFY `T` lines are the existing kinds. A settle read is a `VERIFY` T line.

## API sketch (names may be refined, semantics may not)
```c
typedef enum { WGM_T_SP, WGM_T_MODE, WGM_T_FAN, WGM_T_COUNT } wgm_target_t;
typedef enum { WGM_MODE_OFF, WGM_MODE_HEAT, WGM_MODE_COOL } wgm_mode_t;
typedef enum { WGM_FAN_AUTO, WGM_FAN_LOW, WGM_FAN_HIGH } wgm_fan_t;
typedef struct { wgm_target_t target; uint16_t value; } wgm_intent_t;
bool write_guard_matter_check(const wgm_status_t *st, ps_health_t h, const reg_model_t *m,
                              const wgm_intent_t *in, int64_t now_ms, wgm_reject_info_t *why);
void write_guard_matter_init(write_guard_matter_t *g);
bool write_guard_matter_intent(write_guard_matter_t *g, const poll_sched_t *s, const reg_model_t *m,
                               const wgm_intent_t *in, int64_t now_ms, wgm_events_t *ev);
bool write_guard_matter_step(write_guard_matter_t *g, poll_sched_t *s, reg_model_t *m, const wg_env_t *env,
                             ps_txn_t *txn, wgm_events_t *ev, int64_t *wait_until_ms); /* <= 1 txn, else poll_step */
void write_guard_matter_bus_event(write_guard_matter_t *g, wgm_bus_event_t e, int64_t now_ms, wgm_events_t *ev);
bool write_guard_matter_may_transmit(const write_guard_matter_t *g, const poll_sched_t *s, int64_t now_ms);
void write_guard_matter_get_status(const write_guard_matter_t *g, int64_t now_ms, wgm_status_t *out);
size_t write_guard_matter_format_event(char *buf, size_t n, const wgm_event_t *e);
```
- It reuses `wg_env_t` / `wg_write_fn` from `write_guard.h`, and `poll_sched_ready_ms`, `poll_sched_complete`, `poll_sched_health` and `poll_sched_addr`.
- Write transactions go before due polls, as WR6.
- `wait_until_ms` = min(poll wait, next debounce end, next spacing end, next settle read, next expiry).

## Part B: inverse mapping (`mapping_inverse.c`, pure)
| Function | Input (Matter, *external* enums) | Output |
|---|---|---|
| `mapping_inverse_setpoint(int16_t centi, ...)` | Occupied Heating or Cooling setpoint, 0.01 °C | raw tenths rounded to the **nearest 0.5 °C, quarters up**: `((c + 25) / 50) * 50 / 10`. `c` outside 500..4000 -> reject `range` (PR4) |
| `mapping_inverse_system_mode(uint8_t)` | Off 0, Cool 3, Heat 4 | MODE intent. Any other value (Auto 1, FanOnly 7, ...) -> reject `system_mode` (PR2) |
| `mapping_inverse_fan_mode(uint8_t)` | `MAP_FANMODE_*` (020) | LOW, HIGH, AUTO. OFF -> reject `fan_off` (PR3). MEDIUM, ON, SMART, other -> reject `fan_mode` |
| `mapping_inverse_percent(bool null, uint8_t)` | PercentSetting | 1-75 -> LOW, 76-100 -> HIGH. 0 -> `fan_off`, null -> `percent`, > 100 -> `percent` |

Both occupied setpoints map to the same SP intent (PR4). SetpointRaiseLower reuses `mapping_inverse_setpoint` on (current 231 + amount) in 021b.

## Acceptance checks
1. `firmware/test/host` passes with 0 failures. Report the count (was 201 + the 020 additions). Every **019 test passes unchanged** (the console policy is untouched).
2. **`test_e2e_matter_write.c`** with the fake slave. The 100 ms gap rule is active. At the end of every scenario two checks run: FC06 frames are >= 15000 ms apart, and there is **at most one FC06 per op**. Required scenarios:
   - (a) **Inertness:** 10 simulated minutes of polling without intents give 0 FC06 and no PRE/WRITE/VERIFY.
   - (b) **Check, table-driven:** every reject reason of MW2, incl. 245/246 needed only with bit 5, flag 4 ends, flags 0/4/5 allowed, health DEGRADED/OFFLINE/STOPPED/LATCHED.
   - (c) **SP happy path:** 2 s debounce, then PRE/WRITE/VERIFY, DONE, model fresh, hour/day counted.
   - (d) **Coalescing:** 5 SP intents within 1.5 s give one FC06 with the last value.
   - (e) **MODE:**
     - Off (RMW bit 7);
     - Off -> Heat with 233 = 3 (only 201);
     - Off -> Cool with 233 = 3 (233 first, then 201 >= 15 s later);
     - op1 fails -> 201 is never written;
     - Heat -> Cool while on (233 only);
     - Off -> Off SKIP.
   - (f) **233 = 0 (V6):** request equal to the D15 mode -> no 233 write; different -> 233 := 3/5; never 0.
   - (g) **FAN:** the three codes; LOW in night -> SKIP; undefined code at PRE -> `undefined_mode`, no FC06; standby -> `standby`.
   - (h) **RMW** preserves bit 4, bits 3/5/6 and bits 8-15 for both 201 fields. Bits 0-2 are untouched by MODE, bit 7 by FAN.
   - (i) **Local change wins:**
     - a panel change seen by a POLL during the debounce -> DROP, no FC06;
     - a change between the debounce and PRE -> DROP at PRE.
   - (j) **Spacing:** intents on all three targets in 1 s -> FC06s at >= 15 s intervals, in fill order.
   - (k) **Caps:** the 61st frame in an hour bucket is rejected, the 501st in a day; bucket rollover resets them.
   - (l) **Bursts** (new fake scripts, below):
     - l1: the burst covers the WRITE echo + immediate VERIFY, and the write landed -> the settle read at +15 s gives LANDED; 1 FC06, failures 0.
     - l2: as l1, but the write was lost -> FAIL not_landed, counted, no resend.
     - l3: the burst covers the first two settle reads -> the third decides.
     - l4: the burst covers all three -> FAIL unverified, counted.
     - l5: **E.5 replay**. A landed FAN AUTO write triggers a burst at +5.8 s for 6.5 s, and a FAN HIGH intent arrives at +5.5 s. Its FC06 goes out at >= 15 s, outside the burst -> DONE on the first attempt.
     - l6: **unsolicited burst** (D.9x, no write) -> polls BADFRAME, DEGRADED. A new intent is rejected `health`. An intent already pending waits and runs after ONLINE.
     - l7: a local change during the settle -> SUPERSEDED, not counted.
     - l8: WRITE exception -> FAIL write_EXC, counted, no settle reads.
   - (m) **Latch:** 3 consecutive counted failures -> `A LATCHED`, later intents rejected `latched`. DONE in between resets the count.
   - (n) **Bus events and A6 analog.** Each event while pending, between PRE and WRITE, and while settling: no TX afterwards. `poll_sched_stop` / `poll_sched_latch` / `set_addr` **without** the hook -> no TX, verify_lost counted. DEGRADED -> settle reads still run.
   - (o) **Expiry** at 60 s while DEGRADED.
   - (p) **MW12 strings** exact for every event.
3. **Fake slave additions** (additive, the existing scenarios unchanged):
   - `fake_burst(from_ms, to_ms, write_lands)`: every reply that starts inside the window is BAD_FRAME. An FC06 inside it is stored or not per `write_lands`.
   - `fake_burst_after_write(reg, delay_ms, len_ms)`.
   - `fake_panel_set(reg, value, at_ms)`: a scheduled local change.
4. **Part B** in `firmware/matter/test/host`: rounding table (2224 -> 220, 2225 -> 225, 2274 -> 225, 2275 -> 230, 499/4001 reject), every SystemMode / FanMode / percent row of the table. Report the count.
5. **Mutation proofs** (revert before hand-back, report the outputs). Each must fail at least one test:
   - `WGM_FC06_SPACING_MS` 15000 -> 5000 (l5 must fail);
   - `WGM_SETTLE_MS` -> 0;
   - local-change check removed;
   - fan mask 0x0007 -> 0x0087;
   - one automatic FC06 resend added on not_landed;
   - consecutive -> never reset;
   - the STOPPED/LATCHED TX check removed.
6. `idf.py build` of `firmware/` (read and write images) passes, with ELF modes unchanged: the new sources are not compiled there. `build-verifier` confirms the phase-1 write ELF has no `write_guard_matter_` symbol.

## Test strategy
Everything here is pure and host-tested: the policy with the fake slave (part A) and the inverse mapping (part B). No target code. The IDF glue, the Matter PRE_UPDATE path and the queue are in 021b. Hardware evidence comes from 022.

## Out of scope
- `bus_task` glue, Kconfig `DMT_MATTER_WRITE`, lint/ELF/guard modes, PRE_UPDATE, SetpointRaiseLower handling, the attribute republish (021b).
- Console writes (019, unchanged).
- Any bus timing change.
- Persisting counters (RAM only).
- Block writes.
- Writing 233 = 0, 247, 200, 202/203, 245/246.

## Escalate (stop, report)
- The console policy tests need a change.
- A rule above cannot be met without touching `poll_sched` or `reg_model`.
- Any scenario shows two FC06 frames < 15 s apart, a resend, a gap < 100 ms, or TX in STOPPED/LATCHED.

## Decisions for the user (batched; recommended default first)
- **V1. Verify-after-settle rule (W-style).** This amends PR6's "VERIFY retried once on BADFRAME". The immediate retry falls inside the same burst.
  - The rule: always one immediate VERIFY. If that does not confirm, settle reads at **+15 s, +20 s, +25 s** after the WRITE (M = 3, K = 5 s). Classify LANDED / NOT_LANDED / SUPERSEDED / UNVERIFIED. **Never resend FC06.** The Matter attribute follows the bus value.
  - Basis: E.5 burst at +5.8..+12.2 s, D.8 bursts of about 1 s, 4-5 s after operation start.
  - **Recommended: as stated.**
  - Alternatives: shorter (S = 10 s, risks reading inside a burst) or longer (S = 30 s, slower feedback).
- **V2. FC06 spacing.** **Recommended: >= 15 s between any two FC06 frames** (PR6 had 5 s), and none while a write is settling. The second E.5 write at +5.8 s landed in the burst its predecessor probably triggered. Cost: a second change within 15 s waits, but newest-wins coalescing keeps the queue short.
- **V3. Latch.** **Recommended: 3 consecutive counted failures**, reset by any DONE/LANDED, latched until reboot. The console image counted per boot (W7), but a production node runs for months.
- **V4. PRE failure.** **Recommended:** the intent ends `ABORTED`, not counted, because no FC06 was sent. The user re-issues it.
- **V5. Exception reply to FC06.** **Recommended:** an immediate FAIL (counted), no settle. A valid exception frame means the slave refused.
- **V6. Heat/Cool under 233 = 0** (interpretation of "never confirm under 233 = 0"). **Recommended:** no 233 write if the D15-derived mode already equals the request; otherwise write 3/5, which ends seasonal auto. 233 = 0 has never been observed on this panel.
- **V7. Caps windows.** **Recommended:** fixed hour/day buckets of the uptime clock (RAM), not sliding windows. Minor.
- **V8. 247 flags.** **Recommended:** reuse W9. Flags 1, 2, 3, 6, 7, 8 reject all Matter writes; flag 4 refuses 5.0/40.0. Today 247 = 0. Minor.
- **V9. Queue.** **Recommended:** one pending slot per target (SP, MODE, FAN) with newest-wins coalescing, transported over the existing `bus_task` command queue (depth 8). This replaces the s2 wording "queue depth 4". Minor.
- Minor defaults (orchestrator may take them):
  - rounding: nearest 0.5 °C, quarters up;
  - PercentSetting: 1-75 Low, 76-100 High, 0 and null rejected;
  - FanMode Medium/On/Smart rejected;
  - pending-intent expiry 60 s.
