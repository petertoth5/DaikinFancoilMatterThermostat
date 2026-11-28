# 020 Matter BUS image: bus stack, real read mapping, Fan EP2 read, fixed end-of-frame window

Status: **spec written 2026-11-28 by the architect, not approved.** User decisions B1-B7 below are pending; the orchestrator batches them (S5). This spec implements the approved combined 2b+3 plan: PR1-PR3, PR8-PR10, PR12 and PR14 (user, 2026-11-28, wiki `concepts/firmware-architecture` s6). It replaces spec 018 (018 is superseded). Gate: open. The site logs are in `Knowledgebase/raw/` (`phase1-probe-2026-11-28-*.log`, `-measurement-log.md`), their facts are already in the wiki, and wiki-keeper is adding the citations. Bus-topology items 1, 1b, 3, 4 and 5 are answered on site (wiki `concepts/bus-topology`).

Depends on 006, 011, 014, 015, 016, 017 and 019 (all done). It can run **in parallel with 021a** (see "Parallel work"). Model: **sonnet**, because it needs dual-config CMake, a strict boot order, a change in `rs485_port` and a new endpoint. That is judgement work, not mechanical. After the task: `build-verifier`, then a **full independent `firmware-reviewer`** review. The task touches `rs485_port`, `bus_task` and the bus boot order, so the bus-touching rule applies (S3).

## Goal
`firmware/matter/` becomes the production project:
- The **default build is the BUS image** (PR1). It contains the phase-1 bus stack (`rs485_port`, `mb_rtu`, `mb_link`, `poll_sched`, `reg_model`, `bus_task`) and feeds the real mapping from `bus_task_get_snapshot`:
  - EP1 Thermostat;
  - **new EP2 Fan Control**, read-only.
- It has one shared `dmt>` console with the read-only `mb` commands (PR9).
- **Writes are compiled out** in 020 (B1). The Matter write path is added by 021b.
- The SIM image is kept as a **dev overlay** (`build_sim/`).
- `rs485_port` gets a **fixed end-of-frame window of at least 20 ms** (PR12).
- `bus_task` gets the per-transaction **`G <t> <n>` gap-byte line** (B3).

The resulting image can be installed on its own as the read-only fallback (PR14), using spec 022 variant R.

## Files allowed to change
- `firmware/matter/`:
  - New: `main/Kconfig.projbuild`, `main/dmt_console.c/.h`, `main/bus_source.c/.h`, `main/fan_ep.cpp/.h`, `main/map_console.c/.h`, `sdkconfig.defaults.sim`, `tools/check_matter_bus.py`, `test/host/main/test_bus_mapping.c`, `test/host/main/test_mapping_fan.c`.
  - Edited: `CMakeLists.txt`, `main/CMakeLists.txt`, `main/app_main.cpp`, `main/sim_console.c/.h`, `main/thermostat_ep.cpp/.h` (only to share the reject helper with EP2), `components/mapping/{include/mapping.h, src/mapping.c, CMakeLists.txt}`, `components/matter_bridge/{include/matter_bridge.h, src/matter_bridge.cpp}`, `sdkconfig.defaults`, `.gitignore` (`build_sim/`), `test/host/CMakeLists.txt`, `test/host/main/CMakeLists.txt`, `test/host/main/test_mapping_changed.c` (only for the B6 cases).
  - Deleted: `tools/check_no_bus.py`.
- Phase-1 components, **only** the parts named here:
  - `firmware/components/rs485_port/src/rs485_port.c`: the window constant and one expression (Design 6).
  - `firmware/components/bus_task/src/bus_task.c`: the G line (Design 7).
  - `firmware/components/poll_sched/src/txn_log.c` and `test_host/test_txn_log.c`: G lines parse as "ignored". `include/txn_log.h` only if a doc comment needs it.
- `firmware/README.md`: a new section "Matter image" (build variants, commands, guard modes).

**Not allowed:**
- any other file under `firmware/components/**`, `firmware/main/**`, `firmware/tools/**` or `firmware/test/**` (read-only reuse is fine; `fake_slave.c` is compiled by path);
- `daikin_regs` (the PR1 poll set already matches, acceptance 3);
- `managed_components`, both `dependencies.lock` files (no new dependency);
- `docs/**`, `Knowledgebase/**`, `tasks/**`.

## Wiki pages relied on
- `concepts/firmware-architecture`:
  - s2: components, threading, console rule;
  - s3: timing D16, polling D6, health D21, fallbacks D17, gate/lint D10/D20, NVS wear;
  - s4: DE rules, GPIO;
  - s5: EP1/EP2 as amended by PR2/PR3, PR8, degradation;
  - s6: PR1-PR14, 2b-P2..P6, OS5, T4, 006-a/b/c;
  - s7: D.2/D.3/D.5/D.7, D.8 gap analysis, D.9x;
  - s8: S7 tick item, 016 open items (a)/(b).
- `concepts/register-map` ("First live values", "Block reads", "Production use").
- `concepts/flag-registers` (201 bits 0-2 observed, bit 7 standby, 104 bits 0/1/11, "Season and STAT bit 1").
- `concepts/web-restriction-flags` (247 bit 5).
- `concepts/bus-topology`.
- Specs 006, 011, 014, 016, 017, 018 (design reused), 019.

## Design
1. **Kconfig and build variants (B2).**
   - `main/Kconfig.projbuild` adds the choice `DMT_SOURCE` with `DMT_SOURCE_BUS` (**default**) and `DMT_SOURCE_SIM`.
   - It pulls in the phase-1 bus menu unchanged with `rsource "../../main/Kconfig.projbuild"`. If the IDF v6.0.2 parser rejects that, copy the `DMT_*` options verbatim and say so; `build-verifier` then diffs the blocks.
   - `sdkconfig.defaults` adds `CONFIG_UART_ISR_IN_IRAM=y` (M2 guard). `sdkconfig.defaults.sim` holds `CONFIG_DMT_SOURCE_SIM=y`.
   - `CMakeLists.txt` after `project()` has these `FATAL_ERROR` guards:
     - SIM while the binary dir is not named `build_sim`;
     - BUS while it is named `build_sim`;
     - `CONFIG_DMT_BUS_WRITE` set at all. Console writes never go into a Matter image (PR9).
   - Commands:
     ```
     idf.py build                                      # BUS (default), build/
     idf.py -B build_sim -D SDKCONFIG=build_sim/sdkconfig -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.sim" build
     ```
   - An existing `firmware/matter/sdkconfig` from the 2a SIM era must be regenerated: delete it and reconfigure. Say so in the README.
2. **Components.**
   - `EXTRA_COMPONENT_DIRS` adds `../components/{mb_rtu,rs485_port,mb_link,poll_sched,bus_task,write_guard}` in both variants. `write_guard` is header-only while `CONFIG_DMT_BUS_WRITE` is off. `bus_task` REQUIRES it.
   - The variant is chosen in the sources with `#if CONFIG_DMT_SOURCE_BUS`. Unreferenced code is not linked, and the guard proves this for each variant (Design 9).
3. **`bus_source.c/.h`** (C, main, BUS only). As 018 Design 3, unchanged:
   - It is the only Matter file that includes `bus_task.h` or `mb_link.h`.
   - `s_cfg` is filled from Kconfig field for field, as in phase-1 `main.c`.
   - It has the compile-time `#error` "console UART == bus UART".
   - Functions: `bus_source_hold_receive()`, `bus_source_console_ok()` (T4), `bus_source_register_console()`, `bus_source_start()`.
   - `bus_source_snapshot(reg_model_t *, int64_t *now_ms)` uses a static `bus_snapshot_t` and is called only from the Matter context. It uses the `esp_timer` ms clock.
   - The header has `extern "C"` guards and exposes no bus type.
4. **`dmt_console.c/.h`** (neutral). As 018 Design 4:
   - `dmt_console_create()` gives prompt `dmt>`, task stack 8192, the UART or USB-Serial-JTAG branch as in phase 1, and `help`.
   - `dmt_console_start()` starts the REPL.
   - `esp_console_new_repl_*` appears nowhere else in the Matter tree.
   - `sim_console` no longer creates a REPL. `sim_console_register()` registers `sim`; the command texts are unchanged.
   - New `map_console.c`: `map show` prints the current EP1/EP2 mapping and the flags `sp_observed`, `season_auto`, `limits_conflict`, `fan_night` and `fan_undefined`. It computes them from a fresh snapshot with its own `map_state_t`, like 016 `sim show`. This is the "console flag" of PR2/PR3.
   - Contents per build:
     - BUS: `help`, `mb` (full 006 read command set unchanged; `mb write` does not exist because `CONFIG_DMT_BUS_WRITE` is off) and `map`;
     - SIM: `help`, `sim` and `map`.
5. **`app_main` order (BUS)**, 018 Design 5 with EP2 added:
   1. `bus_source_hold_receive()`, the **first statement**;
   2. `bus_source_console_ok()`; on failure log and return, with the hold kept;
   3. `esp_log_level_set("uart", ESP_LOG_WARN)`;
   4. NVS, Wi-Fi init + force STA (017), node, EP1, **EP2**, reset button;
   5. `dmt_console_create()` + `bus_source_register_console()` + `map_console_register()`;
   6. `bus_source_start()`;
   7. `esp_matter::start`;
   8. `matter_bridge_start(...)` with `bus_source_snapshot`;
   9. `dmt_console_start()`.

   Rules:
   - Any failure in steps 1-5 returns **before** step 6.
   - Polling starts after a clean 5 s silence check whatever the commissioning state (2b-P5).
   - Add one info log line after step 4: `dmt-matter source=bus writes=none` (SIM: `source=sim`). 022 checks it.
   - SIM: the same order without steps 1-3 and 6, with `sim_console_start()` + `sim_console_register()` and `sim_console_snapshot`.
6. **End-of-frame window, PR12 (bus-touching).** In `rs485_port.c` `rs485_port_transact`:
   - Add `#define EOF_WINDOW_MIN_US 20000`.
   - Change `window_us` to the maximum of the current expression and `EOF_WINDOW_MIN_US`.
   - At 100 Hz (phase 1) the current expression is already 20000 µs, so the phase-1 behaviour is numerically unchanged.
   - At 1000 Hz (Matter) the window grows from about 5 ms to 20 ms. `collect_reply` compares against `esp_timer` µs, so the silence is at least 20 ms.
   - No other line in `rs485_port` changes: DE order, `uart_*` calls and the gap-byte flush stay as they are. The comment cites PR12.
7. **G line (B3).** In `bus_task.c`, right after each completed transaction (every kind):
   - Read `mb_link_get_counters()`.
   - If `gap_bytes` grew since the last transaction, emit `G <t_start_ms> <delta>` (`t` = the transaction's start, same clock as `T` lines; `delta` = decimal bytes).
   - It is emitted **whatever the `mb log` setting**, like W/A lines. Reason: on site the POLL lines were off during E and D.9, and the evidence was lost.
   - Bytes that piled up while polling was off show up on the first transaction after `mb poll on` (the D.9x case).
   - The line exists in every image that links `bus_task`, phase 1 included once rebuilt. No other `bus_task` change.
   - `txn_log_parse` returns "ignored" for G lines (like W/A).
   - The polling-mode framing-error counter is **deferred**. It would need a UART event queue in the `rs485_port` transact path.
8. **Mapping (`components/mapping`, pure).**
   - **EP1:** keep the 016 functions. Remove the PROVISIONAL wording: the values are confirmed by D.3/D.7 (wiki `register-map`, `flag-registers`):
     - 233: 3 = Heat, 5 = Cool;
     - 231 is the setpoint and 008 is not mapped;
     - 104 answers on this panel, so D15 uses STAT bit 1/bit 0 under 233 = 0;
     - "both or neither" stays unusable.
   - **B6:** if 247 bit 5 is set and 245 or 246 is unusable, the limits are unusable (keep the old ones + `limits_conflict`). The WEB restriction is no longer dropped silently (016 open item b).
   - **B7:** 016 open item (a) is unchanged.
   - **EP2, new `mapping_fan(map_state_t *, const reg_model_t *, int64_t now_ms, map_fan_t *out)`** and `mapping_fan_changed()`. Constants in `mapping.h` (fixed here, so 021a can use them):
     ```c
     #define MAP_FANMODE_OFF 0
     #define MAP_FANMODE_LOW 1
     #define MAP_FANMODE_MEDIUM 2
     #define MAP_FANMODE_HIGH 3
     #define MAP_FANMODE_ON 4
     #define MAP_FANMODE_AUTO 5
     #define MAP_FANMODE_SMART 6
     #define MAP_FAN_SEQ_OFF_LOW_HIGH_AUTO 3
     typedef struct { uint8_t fan_mode; bool pct_setting_valid; uint8_t pct_setting; uint8_t pct_current;
                      bool night_flag; bool undefined_flag; } map_fan_t;
     ```
     The enum values are *external* (Matter FanModeEnum / FanModeSequenceEnum). Verify them against the CHIP headers in `managed_components` and report.
   - Rules, from fresh OK 201 only (otherwise keep the last value):

     | 201 | FanMode | PercentSetting | PercentCurrent | Flags |
     |---|---|---|---|---|
     | bit 7 = 1 (standby), any bits 0-2 | Off (B5) | 0 | 0 | - |
     | bits 0-2 = 000 | Auto | null | 50 (B5, nominal) | - |
     | 001 | Low | 50 | 50 | - |
     | 010 (night) | Low | 50 | 50 | `night_flag` |
     | 011 | High | 100 | 100 | - |
     | 100-111 | keep last | keep | keep | `undefined_flag` |

     If B5 is answered differently, only this table changes.
   - Initial value: Auto, null, 0, no flags.
9. **EP2 endpoint (`fan_ep.cpp/.h`).**
   - `endpoint::fan::create` with FanModeSequence 3, and the initial values above.
   - PRE_UPDATE rejects every external write on EP2, as EP1 does (`ESP_ERR_NOT_SUPPORTED`, warning log).
   - Own updates go through an `update_own` helper with the same guard flag pattern as `thermostat_ep_update_own`.
   - **NVS:** check in esp_matter 1.6.1 which Fan Control attributes are NONVOLATILE *(external)*. For each one the bridge updates, apply `set_deferred_persistence`, as 016 did for EP1, and report the list.
   - **CHIP fan-control server coupling** *(external, unverified)*: the server may react to FanMode/PercentSetting changes, for example by rewriting PercentSetting. Read the 1.6.1 server code and report what it does. If an own update is overwritten or rejected by the server, escalate.
10. **Bridge.**
    - `matter_bridge` gains EP2: the endpoint id plus an update function that takes the cluster id.
    - It pushes only changed groups (2a-10) and stays source-agnostic (no bus header).
    - First cycle `first=true` as in 016.
11. **Guard `tools/check_matter_bus.py`** replaces `check_no_bus.py`. Its interface is that of 018 Design 8: `--self-test`, `--sources <root>` (reuse of `scan_tree`), and `--nm <nm> --mode sim|bus <elf>`. Names are matched after stripping leading `_`, defined and undefined.

    | Mode | Forbidden prefixes | Required (defined) |
    |---|---|---|
    | `sim` | `mb_link_`, `rs485_port_`, `mb_rtu_`, `bus_task_`, `write_guard_`, `bus_write_`, `mbc_`, `mbm_`, `mbs_` | `app_main` |
    | `bus` | `mbc_`, `mbm_`, `mbs_`, `mb_link_write`, `mb_rtu_build_fc06`, `mb_rtu_parse_fc06`, `mb_rtu_fc06_`, `write_guard_`, `bus_write_` | `app_main`, `mb_link_hold_receive`, `mb_link_read`, `mb_rtu_build_fc03`, `bus_task_start` |

    - Empty `nm` output or a missing `app_main` fails in both modes.
    - Wiring: pre-link `--self-test` + `--sources`; POST_BUILD `--nm --mode` from `CONFIG_DMT_SOURCE_BUS` (say which CMake mechanism worked).
    - 021b adds the mode `bus-write`. Keep the mode table data-driven.

## Bus-safety rules (BUS image)
- S1. "+ A B -" and CP are never touched. The node is the sole master (D1).
  - Timing, pacing, retries, health, silence check, latch, address and the read whitelist are the phase-1 code and Kconfig defaults: gap 100 ms, timeout 500 ms, 1 retry, fast 5 s, slow 60 s, OFFLINE after 5, probe 30 s, silence 5 s, addr 1.
  - The only bus behaviour change is the 20 ms window (Design 6).
- S2. The DE hold is the first statement of `app_main`, before NVS, Wi-Fi and BLE (OS5). A failed hold is fatal (006-b). No read before a clean silence check (006-c). Activity latches until reboot.
- S3. FC03 only. No write source is compiled. `CONFIG_DMT_BUS_WRITE=y` fails CMake, and the guard forbids every write symbol.
- S4. The console is never on the bus UART: `#error` + runtime check before `bus_task` starts (T4). If the REPL cannot be created, `bus_task` is not started, so there is no bus traffic without the `mb poll off` fallback.
- S5. Only `rs485_port` touches the UART and the DE/TX GPIOs. The phase-1 lint (`check_bus_access.py` R4-R6) runs on the Matter tree through `--sources`. `reset_button` uses GPIO0 only.
- S6. Poll set = PR1: fast 000, 008, 104, 201, 231, 233; slow 105, 202, 203, 245, 246, 247, plus 001/009, which go unsupported on their first exception 02 (observed in D.3). This is the current `daikin_regs` table, so no change. Block reads stay off (PR12).
- S7. OS5 still applies: only the BUS image may run with A/B wired. The **SIM image never runs with A/B wired** (it does not drive DE). The README and 022 say so.

## Unverified assumptions (state them in the report)
- The 1000 Hz tick does not starve `bus_task` (priority 10, core 1). Acceptance 9 reports the third-party task table, and the reviewer judges it.
- A 20 ms window is long enough for the panel's inter-byte gaps. Phase-1 evidence: replies were whole at 20-30 ms, with `max_byte_interval_us` about 1046 µs outside bursts.
- The CHIP fan-control server coupling (Design 9).
- The Matter FanMode enum values (Design 8).
- Whether HA shows EP2 as a fan entity *(external)*.

## Acceptance checks
1. **BUS build** (`idf.py build` in `firmware/matter`, capped `-j2` as 015):
   - 0 warnings from our files;
   - lint via `--sources` passes;
   - guard `--mode bus` passes;
   - image < 75 % of `factory` (report bytes and %).
2. **SIM build** (`build_sim/` command above): 0 own warnings and guard `--mode sim` passes. Report the size.
3. **Generated sdkconfigs:**
   - BUS has `CONFIG_DMT_SOURCE_BUS=y` and SIM has `CONFIG_DMT_SOURCE_SIM=y`;
   - both have `CONFIG_UART_ISR_IN_IRAM=y` and `CONFIG_DMT_BUS_WRITE` not set;
   - every `CONFIG_DMT_BUS_*` / `CONFIG_DMT_POLL_*` value equals `firmware/sdkconfig`;
   - report whether `rsource` worked;
   - the `daikin_regs` groups equal S6 (list them from the table).
4. **Guard self-test:**
   - every forbidden prefix in each mode is caught, defined and undefined, with `_` and `__`;
   - near-misses are not caught;
   - each missing required symbol fails;
   - empty output fails and a missing `app_main` fails;
   - report the case count.
5. **Failure proofs** (scratch copy or revert; report the outputs):
   - (a) BUS with a referenced `mb_link_write_dummy()` fails POST_BUILD;
   - (b) SIM referencing `bus_task_start` fails;
   - (c) `CONFIG_DMT_BUS_WRITE=y` in `firmware/matter` fails CMake;
   - (d) SIM config in `build/` fails CMake, and BUS in `build_sim/` fails CMake.
6. **Grep checks (Matter tree):**
   - `mb_rtu.h` and `rs485_port.h` are never included;
   - `bus_task.h` and `mb_link.h` only in `main/bus_source.c`;
   - the only `mb_link_*` call is `mb_link_hold_receive` in `bus_source.c`;
   - `bus_task_command` is never called from Matter code (020 has no Matter -> bus path);
   - `esp_console_new_repl_` only in `dmt_console.c`;
   - `mapping`, `matter_bridge` and `sim_source` include no bus header;
   - `bus_source.c` includes no esp_matter/CHIP header;
   - `check_no_bus.py` is gone and unreferenced.
7. **Phase-1 regression:**
   - `idf.py build` (read image) and the `build_write/` write build in `firmware/` pass, with lint and ELF modes;
   - `firmware/test/host` passes; report the count (was 201) plus the new txn_log G cases;
   - `git diff --stat -- firmware ':!firmware/matter'` shows only the phase-1 files of "Files allowed" (`rs485_port.c`, `bus_task.c`, `txn_log.c`, `test_txn_log.c`, optionally `txn_log.h`) and `firmware/README.md`;
   - inspection shows the 100 Hz window value unchanged (20000 µs).
8. **Host tests** in `firmware/matter/test/host`: all pass; report the count (was 62).
   - `EXTRA_COMPONENT_DIRS` adds `poll_sched` and `write_guard` (headers); `fake_slave.c` is compiled by path.
   - `test_bus_mapping.c`: fake slave -> `poll_step` -> `reg_model` (stale 15000/180000) -> `mapping_thermostat` + `mapping_fan`. The 100 ms gap rule is active in every scenario. Scenarios (018 acceptance 7 plus fan):
     - all registers answer with the D.3 values (wiki `register-map`): LocalTemperature, setpoints from 231, limits 1600/2800, Heat, Fan High 100/100;
     - dead slave -> OFFLINE, LocalTemperature null at 15 s, the rest kept (PR8);
     - recovery;
     - 001/009 exception 02 -> unsupported, never polled again;
     - 233 = 0 with 104 bit 1 -> Heat, bit 0 -> Cool, both/neither -> last season + `season_auto`;
     - polling never started -> null/defaults;
     - HEALTH exception 02 on 000 while OFFLINE is a failed read (U5).
   - `test_mapping_fan.c`: the Design 8 table row by row; codes 4-7 keep the last value with `undefined_flag`; standby with every code; stale 201 keeps; `mapping_fan_changed` bits.
   - B6 cases: 247 bit 5 with 245/246 stale or unsupported -> limits kept + `limits_conflict`.
9. **Report, do not change:** core affinity and priority of the CHIP task, NimBLE host, Wi-Fi task, esp_timer and the console task, from the BUS `sdkconfig`. The reviewer judges starvation risk for `bus_task` on core 1.
10. No `dependencies.lock` change and no `managed_components` edit.

## Code-inspection checklist (`firmware-reviewer`)
- I1. BUS: the hold is the first statement. SIM: no bus call and no bus include.
- I2. The order is that of Design 5. Every failure before `bus_source_start` returns without starting `bus_task`.
- I3. S4: `#error` plus the runtime check.
- I4. `s_cfg` matches phase-1 `main.c` field for field. No hard-coded timing or address.
- I5. The snapshot getter blocks only for the copy and runs only in the Matter context. No CHIP lock is taken in bus code.
- I6. No Matter -> bus path. No write source compiled. Phase-1 diff limited to Design 6/7 and txn_log.
- I7. Design 6: one constant and one `max`. The DE order, the `uart_*` calls and the gap-byte flush are untouched. Correct at 100 Hz and 1000 Hz.
- I8. Design 7: the G line is emitted after the transaction, not inside `mb_link`. No extra bus access and no blocking. The counter delta is saturating-safe.
- I9. Guard modes wired from Kconfig; a mismatch cannot pass (proofs 5a/5b/5d).
- I10. EP2 rejects external writes. Deferred persistence is set on every NONVOLATILE attribute the bridge updates. The fan-server coupling report is checked.
- I11. Acceptance 9 table reviewed.

## On-device checks (bench, MAX485-M or bare board, **A/B open**; OS5)
- E1. BUS image, 5 boots:
  - `# dmt-probe v1 ...` and `# silence check: started 5 s` appear without `mb log on`;
  - the log line `dmt-matter source=bus writes=none` appears;
  - prompt `dmt>`;
  - `help` lists `mb` and `map`, not `sim`.
- E2. `# silence ok, polling on`, then `H ... ONLINE` -> `DEGRADED` -> `OFFLINE`, while Wi-Fi and the fabrics rejoin.
  - HA (or chip-tool) shows EP1: LocalTemperature unknown, setpoint seed or NVS value, Heat.
  - EP2 is present: Auto, PercentSetting null.
- E3. `mb status`:
  - `write: compiled out`, faults 0, `gap_bytes` 0;
  - no G line;
  - report the stack high-water (phase 1: 2768 B; must be >= 1024 B);
  - `mb poll off` / `mb poll on` / `mb silence 5` work.
- E4. DE (multimeter vs GND) about 0 V idle and during the OFFLINE probes. Near 3.3 V: STOP (F3).
- E5. Writes from HA or chip-tool to the EP1 setpoint, SystemMode and the EP2 FanMode are rejected (`rejected external write`), and the values are unchanged.
- E6. SIM image (`build_sim/`):
  - 016 O1-O6 pass at `dmt>`;
  - `sim set 201 1|2|3|0|131` gives in HA Low 50 / Low + `map show` `fan_night` / High 100 / Auto / Off;
  - `sim set 201 4` keeps the value + `fan_undefined`.
- E7. The on-site read-only check is spec 022 section R (variant R install) or the read part of section W.

## Test strategy
- Host (pure):
  - mapping EP1 + EP2;
  - the bus -> mapping chain with the fake slave;
  - txn_log G parsing;
  - the guard script (self-test).
- Target (inspection + builds + ELF proofs + E1-E7): `bus_source`, `dmt_console`, `map_console`, `fan_ep`, the bridge, `app_main`, the `rs485_port` window and the `bus_task` G line.
- `mb_link` and `rs485_port` stay off the host (D12).

## Parallel work
- 021a may run at the same time. Shared files are only `firmware/matter/components/mapping/CMakeLists.txt` and `firmware/matter/test/host/main/CMakeLists.txt` (one-line additions each). Whichever lands second rebases.
- 021a part B uses the `MAP_FANMODE_*` constants exactly as written in Design 8.

## Out of scope
- Matter writes, PRE_UPDATE acceptance, queue, SetpointRaiseLower (021b).
- Block reads, timeout re-tune, the MCPWM DE check (PR12 deferred).
- The framing-error counter.
- Node GND, MAX3485 (022 / later).
- Any `daikin_regs` change.
- The phase-1 checklist docs.
- OTA, scheduling, certification, SmartThings.

## Escalate (stop, report)
- A phase-1 file other than those listed needs a change.
- `rsource` and the verbatim copy both fail.
- The guard mode cannot be read at POST_BUILD.
- esp_matter needs its own REPL on UART0.
- An image is > 75 % of `factory`.
- The fan-control server overwrites or rejects the bridge's own updates.
- A third-party task at priority > 10 is pinned to core 1 and the reviewer judges it a risk.
- Any host scenario shows a request < 100 ms after the previous one.

## Decisions for the user (batched; recommended default first)
- **B1. Writes in 020.**
  - **(a) Recommended:** compiled out. The Matter BUS build contains no FC06 source, and the guard forbids every write symbol. The 020 image is then provably write-free, which makes it the safe read-only fallback (PR14), and 021b adds writes as one reviewed step.
  - (b) Compiled in but unreachable. Rejected: inertness can only be shown by inspection, and the review grows.
- **B2. Build layout.**
  - **(a) Recommended:** BUS = default `build/`, SIM = `build_sim/` overlay. CMake refuses a mismatch (proof 5d).
  - 021b then makes `build/` the BUS + writes production image and adds `build_ro/` for this read-only image.
- **B3. "After the trip" diagnostics.**
  - **(a) Recommended:** the `G <t> <n>` line now (cheap; `bus_task` only; always printed), and defer the framing-error counter. The counter needs a UART event queue in the `rs485_port` transact path, which is the most safety-critical code.
  - (b) Both now.
  - (c) Neither.
- **B4. End-of-frame window.** Implemented as `max(tick-derived, 20 ms)`, so phase 1 is numerically unchanged. Information only. PR12 already decided the window.
- **B5. Fan while in standby, and PercentCurrent.**
  - **(a) Recommended:**
    - standby reports FanMode Off, PercentSetting 0 and PercentCurrent 0 (the fan is not running);
    - Auto reports PercentCurrent 50, a nominal value: the real speed is unknown because 015 MOT_SET gives exception 02;
    - 021b then rejects fan writes while in standby.
  - (b) FanMode always mirrors bits 0-2, so HA shows e.g. High while the thermostat is Off.
- **B6. 247 bit 5 set with 245/246 unusable.** **(a) Recommended:** the limits become unusable (keep + `limits_conflict`), instead of silently dropping the supervisor restriction. Today 247 = 0, so this has no effect on site.
- **B7. 016 open item (a)**, leaving standby while 233 is not fresh. **Recommended:** keep as is. 233 is polled every 5 s, so the effect lasts at most one poll cycle.
