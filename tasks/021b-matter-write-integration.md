# 021b Matter write integration: PRE_UPDATE, intent path, SetpointRaiseLower, bus glue, guard modes

Status: **spec written 2026-11-28 by the architect, not approved.** User decisions R1-R3 and P13 below are pending. This spec implements PR1 (production = BUS + writes), PR6-PR9 and PR13/PR14 (user, 2026-11-28, wiki `concepts/firmware-architecture` s6), using the policy of 021a.

**Gate: partly open.** The E results are captured in the wiki (s7 "On-site write image", "On-site after E"), but E stopped at E.5. The items below were **never tested on hardware**. The bench has no slave (user, 2026-11-27), so the **first Matter install is their acceptance**. They are the first control tests in spec 022 section W, and each test is fail-safe:

| Untested item | Why it matters | Covered by | Fail-safe |
|---|---|---|---|
| 201 bit 7 write (standby, E.4) | SystemMode Off / Off -> Heat | 022 W.4, W.5 | RMW of bit 7 only; verify-after-settle; no resend; the panel can undo it by hand; `mb poll off` stops all TX |
| 233 write (season, E.6) | Heat <-> Cool | 022 W.6, at most 60 s, then back (W12 rule kept) | as above; 233 = 0 never written |
| 0.1 °C steps on 231 | PR4 "E may allow 0.1" | **not needed**: writes are rounded to 0.5 °C (PR4, 021a part B), so a 0.1 °C value is never sent | - |
| Out-of-range / clamping on 231 | p4 Note 2 behaviour unknown | **not needed for safety**: the node rejects values outside the live limits before any FC06 (PR5, MW2). 022 W.3 checks the edge (28.0 accepted, 28.5 rejected with no FC06) | no FC06 leaves the node outside the limits |
| `fan max` under a burst (undetermined) | verify-after-settle | 022 W.7 + 021a l1-l5 | V1/V2 in 021a |

Depends on **020 and 021a** (both committed), 019b and 017. Model: **sonnet**: IDF/esp_matter glue, dual-config CMake, a new path from the Matter context to `bus_task`, and the lint/guard modes. After the task: `build-verifier`, then **one full independent `firmware-reviewer`** review of 021a + 021b together (first Matter FC06 path, S3).

## Goal
- The default `firmware/matter` build becomes the **production image**: BUS + Matter writes (PR1).
- A Matter attribute write or SetpointRaiseLower becomes an intent:
  - it is checked on a snapshot in PRE_UPDATE;
  - it is queued to `bus_task`;
  - it is executed by the 021a policy with FC06 through `mb_link_write`.
- The attribute republish follows the outcome (R1).
- A read-only fallback image (`build_ro/`, identical to 020) stays buildable (R3).

## Files allowed to change
- `firmware/matter/`:
  - New: `main/matter_writes.cpp/.h`, `sdkconfig.defaults.ro`.
  - Edited:
    - `main/Kconfig.projbuild`: `DMT_MATTER_WRITE`, bool, `depends on DMT_SOURCE_BUS`, default **y**;
    - `main/CMakeLists.txt`, `main/app_main.cpp`;
    - `main/thermostat_ep.cpp/.h`, `main/fan_ep.cpp/.h` (route PRE_UPDATE to `matter_writes`);
    - `main/bus_source.c/.h` (write view + intent submit);
    - `components/matter_bridge/{include,src}` (hold/release);
    - `CMakeLists.txt` (dir guards), `tools/check_matter_bus.py` (mode `bus-write`), `.gitignore` (`build_ro/`);
    - `test/host/**`: hold/release logic if it is factored pure, see Test strategy.
- `firmware/components/`, only:
  - `mb_rtu/CMakeLists.txt`, `mb_link/CMakeLists.txt`: compile the write sources if `CONFIG_DMT_BUS_WRITE OR CONFIG_DMT_MATTER_WRITE` (plus linux where it exists today);
  - `bus_task/CMakeLists.txt`: `src/bus_mwrite.c` if `CONFIG_DMT_MATTER_WRITE`; `FATAL_ERROR` if both write symbols are set;
  - new `bus_task/src/bus_mwrite.c/.h`;
  - `bus_task/include/bus_task.h`: `BT_CMD_MATTER_INTENT`, `wgm_status_t` in `bus_snapshot_t`, both under `#if CONFIG_DMT_MATTER_WRITE`;
  - `bus_task/src/bus_task.c`: hooks only, as Design 3;
  - `bus_task/src/mb_console.c`: the status line only.
- `firmware/tools/check_bus_access.py` (+ self-test): R7 also allows `mb_link_write*` in `components/bus_task/src/bus_mwrite.c`. Nothing else changes.
- `firmware/README.md`, "Matter image" section: variants, guard mode, `mb status` line.

**Not allowed:**
- `rs485_port`, `mb_rtu.c`, `mb_rtu_write.c`, `mb_link.c`, `mb_link_write.c` (source unchanged), `poll_sched`, `reg_model`, `daikin_regs`;
- `write_guard` sources (021a owns them; a bug found here goes back to 021a as an amendment);
- `bus_write.c`, `mb_console_write.c`, `firmware/main/**`, `check_elf_symbols.py`;
- lock files, `managed_components`, `docs/**`, `Knowledgebase/**`.

## Wiki pages relied on
- `concepts/firmware-architecture`:
  - s2 threading (`bus_task` never takes the CHIP lock), components;
  - s3 writes, gate/lint, NVS wear;
  - s5 EP1/EP2, PR7/PR8 degradation, Commissioning;
  - s6 PR1-PR14, W7, W9, A6;
  - s7 E results, D.9x;
  - s8 verify-after-settle, PR13, E.4/E.6.
- `concepts/register-map` ("FC06 writes", "Production use").
- `concepts/flag-registers`.
- Specs 019, 020, 021a.

## Design
1. **Build variants (PR1, R3).**

   | Image | Dir | Config | Guard mode |
   |---|---|---|---|
   | production | `build/` | BUS, `DMT_MATTER_WRITE=y` | `bus-write` |
   | read-only fallback | `build_ro/` | BUS, `DMT_MATTER_WRITE=n` (`sdkconfig.defaults.ro`) | `bus` |
   | dev | `build_sim/` | SIM (writes impossible: `depends on`) | `sim` |

   CMake refuses a mismatch between the directory and the config. Both phase-1 directory guards stay as they are.
2. **Component CMake.**
   - `mb_rtu_write.c`, `mb_link_write.c` and the 021a matter sources compile with `CONFIG_DMT_MATTER_WRITE`.
   - The console sources (`write_guard.c`, `wg_format.c`, `bus_write.c`, `mb_console_write.c`) **never** compile in a Matter image (`CONFIG_DMT_BUS_WRITE` is FATAL there, 020).
3. **`bus_task` hooks** (`#if CONFIG_DMT_MATTER_WRITE` only; the phase-1 images are unchanged):
   - `write_guard_matter_step` replaces `poll_step`;
   - `command_poll_off`, `command_silence`, `command_addr`, `latch()` and `track_link_faults` call `bus_mwrite_bus_event(...)` **before** the action takes effect, also when nothing is pending (MW8);
   - header suffix ` writes=matter`;
   - `BT_CMD_MATTER_INTENT` (`a` = target, `b` = value) goes to `bus_mwrite_intent`;
   - the snapshot gets `wgm_status_t`;
   - W/A events go through `log_out`, always printed.
4. **`bus_mwrite.c`** (`bus_task` context only):
   - It owns the `write_guard_matter_t`.
   - Its `wg_write_fn` adapter calls `mb_link_write`, with `write_guard_matter_may_transmit()` re-checked directly before the call. This is the **only** `mb_link_write` call site in a Matter image.
   - It maps link results to `ps_res_t` exactly as `bus_write.c` does. No retry.
5. **Matter side (`matter_writes.cpp`, Matter context only).** Called from the PRE_UPDATE callbacks of EP1 and EP2 for external writes. Own updates still bypass the callbacks.
   - Accepted attributes:
     - EP1 OccupiedHeatingSetpoint, OccupiedCoolingSetpoint, SystemMode;
     - EP2 FanMode, PercentSetting.
     - Every other attribute (limits, CSO, FanModeSequence, ...) is rejected as today.
   - Steps:
     1. Decode the value and apply the 021a part B inverse mapping. A reject ends the write.
     2. Take `bus_source_write_view(&model, &health, &wgm_status, &now)`: a fresh snapshot copy, mutex for the copy only.
     3. `write_guard_matter_check`. A reject ends the write.
     4. `bus_source_intent(&intent)` -> `bus_task_command(BT_CMD_MATTER_INTENT, ...)`. A full queue rejects with `busy`.
     5. `matter_bridge_hold(target, outcome_seq, now)` (R1).
     6. Return `ESP_OK`.
   - Reject: log `rejected external write 0x<attr> <reason>` and return the existing error code. The IM status seen by the controller stays unverified (s8).
   - Never blocks on `bus_task`.
6. **SetpointRaiseLower** *(external: esp_matter 1.6.1 / CHIP thermostat server)*.
   - First read the server code and report how the command updates the setpoints.
   - If the update arrives at PRE_UPDATE as a setpoint attribute write, no extra code is needed: step 5 handles it.
   - Otherwise, register a command handler through the public esp_matter API. It computes 231 + amount (0.1 °C × amount, mode Heat/Cool/Both all go to 231) and enters step 5.1 with that value.
   - If neither is possible without editing `managed_components`: escalate.
7. **Republish (PR7 as amended by R1).**
   - While a hold is active for a group, the bridge does not push it. The groups are: SP = both setpoints; MODE = SystemMode; FAN = FanMode + PercentSetting + PercentCurrent.
   - The hold ends when `wgm_status.outcome_seq[target]` differs from the value recorded at hold, or after **60 s**.
   - At release the group is pushed **forcibly** from the bus mapping, even if it equals `last_pushed`, because the attribute holds the optimistic value. After that the bus is the truth (D5).
   - A SKIP/DROP/REJECT/FAIL outcome therefore reverts the optimistic value within one bridge cycle.
8. **`mb status`** (production): `write: matter, failures <k>/3[, latched], hour <n>/60, day <n>/500, pending <sp|mode|fan ...|none>, settling <yes|no>`. The read-only fallback keeps `write: compiled out`.
9. **Guard mode `bus-write`** (in `check_matter_bus.py`, data-driven as in 020):
   - forbidden: `mbc_`, `mbm_`, `mbs_`, `bus_write_`, `mb_console_write`, `write_guard_arm`, `write_guard_command`, `write_guard_step`, `write_guard_disarm` (proves the console policy is not linked);
   - required: `app_main`, `mb_link_hold_receive`, `mb_link_read`, `mb_rtu_build_fc03`, `bus_task_start`, `mb_link_write`, `mb_rtu_build_fc06`, `write_guard_matter_step`.

## Bus-safety rules (production image)
- All of 020 S1-S7 hold unchanged: hold first, silence check, latch, pacing, health, sole master, OS5.
- FC06 only on Matter intents, only to 231, 201 (bits 0-2 / 7 via RMW) and 233 (never 0). The `daikin_regs_write_mask` whitelist and `mb_link_write`'s own refusals stay the last line of defence (D9).
- The 021a policy rules MW1-MW12 apply:
  - no resend;
  - >= 15 s between FC06 frames;
  - settle verify;
  - caps 60/h, 500/day;
  - latch after 3 consecutive failures, until reboot;
  - no TX in STOPPED/LATCHED.
- `mb poll off` stops all TX, writes included (MW8). It is the operator's emergency stop in 022, next to unplugging the node.
- Threading: PRE_UPDATE runs in the Matter context and only queues. `bus_task` takes no new lock and never the CHIP lock.

## Acceptance checks
1. **Production build** (`build/`): 0 own warnings, lint passes, guard `bus-write` passes, size < 75 % of `factory`.
2. **Read-only build** (`build_ro/`): guard `bus`, the ELF has no write symbol, behaviour = 020.
3. **SIM build**: guard `sim`.
4. **Phase 1:** read and write builds pass, unchanged ELF modes, `firmware/test/host` count unchanged from 021a.
5. **Failure proofs** (scratch/revert, report):
   - (a) production with a console symbol referenced (`write_guard_step`) fails;
   - (b) `build_ro/` with `DMT_MATTER_WRITE=y` fails CMake;
   - (c) both `CONFIG_DMT_BUS_WRITE` and `CONFIG_DMT_MATTER_WRITE` set fails CMake;
   - (d) the lint catches `mb_link_write(` in `matter_writes.cpp`.
6. **Grep checks:**
   - `mb_link_write(` only in `bus_mwrite.c` (Matter image) and `bus_write.c` (phase 1);
   - `write_guard_matter.h` only in `bus_mwrite.*`, `mapping_inverse.*`, `bus_source.*`, `matter_writes.cpp` and tests;
   - `bus_task_command` only in `bus_source.c`;
   - no esp_matter/CHIP header in `bus_source.c` or `bus_task`;
   - `git diff` empty for the "not allowed" files.
7. **Host tests** (`firmware/test/host`, `firmware/matter/test/host`): all pass; report the counts.
8. **Report** the SetpointRaiseLower finding (Design 6) with source references.
9. No `dependencies.lock` change, no `managed_components` edit.

## Code-inspection checklist (`firmware-reviewer`, 021a + 021b)
- I1. 020 I1-I5 still hold (hold first, order, T4, cfg, snapshot).
- I2. Exactly one Matter-image `mb_link_write` call site, behind `may_transmit`, reachable only from a WRITE op of the policy.
- I3. PRE_UPDATE never blocks, never touches the bus, and rejects all non-listed attributes. Own updates bypass it.
- I4. Hooks are called before the action takes effect, and also when idle.
- I5. The hold/release cannot leave an attribute stuck. The 60 s cap is always reached.
- I6. The console policy and the console glue are not linked (guard), and the read-only image has no write code.
- I7. The 021a rules MW1-MW12, against the host tests and the mutation proofs.
- I8. Stack: no large locals on the write path in `bus_task`.

## On-device checks (bench, A/B open, no slave; OS5)
- B1. The production image boots:
  - header ends ` writes=matter`;
  - `dmt-matter source=bus writes=matter` (log line extended from 020);
  - `mb status` shows the `write: matter ...` line, `failures 0/3`, `pending none`.
- B2. A/B open gives OFFLINE. An HA setpoint change and a chip-tool SetpointRaiseLower are **rejected** (`rejected external write ... health`). HA shows the old value again after the next cycle or reload. No `T ... WRITE` line, `mb stats` kinds `write 0`.
- B3. Stack high-water >= 1024 B after B2. DE about 0 V.
- B4. The `build_ro/` image: 020 E1-E5 pass.
- The happy path cannot be run on the bench: no slave, accepted 2026-11-27. It is 022 section W.

## Test strategy
- Pure parts are host-tested in 021a.
- If the bridge hold/release decision is factored into a pure helper (recommended: `bridge_hold.c` in `matter_bridge` without esp_matter types), host-test it:
  - release on outcome change;
  - release at 60 s;
  - forced push;
  - two holds on different groups.
- The rest is IDF/esp_matter glue: builds, guard proofs, inspection I1-I8, bench B1-B4 and the install tests of 022.

## Out of scope
- Policy changes (021a).
- Timing re-tune, block reads, MCPWM DE check, framing counter.
- Persisting counters or the latch.
- A console write command in the Matter image (PR9).
- A runtime write-enable switch: the read-only fallback image covers it (R3).
- OTA, scheduling, certification.

## Escalate (stop, report)
- SetpointRaiseLower needs a `managed_components` edit.
- esp_matter does not deliver PRE_UPDATE for a listed attribute.
- The fan-control server fights the hold or release.
- A guard mode cannot be wired.
- The write path needs a change in a "not allowed" file.
- Stack < 1024 B.

## Decisions for the user (batched; recommended default first)
- **R1. Republish hold (amends PR7's "10 s").** **Recommended:** hold until the intent's outcome, capped at 60 s.
  - Reason: debounce 2 s + FC06 spacing up to 15 s + settle up to 25 s can exceed 10 s. With 10 s, HA would show the old value and then the new one again (flicker).
  - Alternative: keep 10 s.
- **R2. Fallback image.** **Recommended:** build `build_ro/` (= 020) together with the production image and take both binaries to the site. If a write test misbehaves, 022 flashes it in the same visit with no extra trip, and Matter stays read-only.
- **R3. No runtime write switch.** **Recommended:** none. Re-flashing `build_ro/` is the switch. A console or NVS switch would be new code in the safety path.
- **P13. Evidence that opens production writes (PR13).** **Recommended:** the root cause of the bursts is **not** required. Writes are enabled at the install when all of these hold:
  - (1) **D.9x** (fact): bursts arrive without our requests, so our writes do not create them, and a write can only coincide with one;
  - (2) **021a host scenarios l1-l8 and the mutation proofs** pass: no resend, >= 15 s spacing, settle classification;
  - (3) **022 section W**: the control tests (setpoint, Off, Off -> Heat, season Cool and back, fan Low/High/Auto) each end DONE, LANDED or SKIP, with the panel normal and no LATCHED;
  - (4) the **24 h soak** of 022 with the production image: error rate < 1 %, 0 offline entries, no LATCHED, panel normal; G lines recorded, clustered at operation starts is expected.

  If (3) fails, flash `build_ro/` (R2) on the same visit. If (4) fails afterwards, the user decides at the next visit.

  Alternative: require the root cause first (node GND test, framing counter build, more site time) before any production write.
