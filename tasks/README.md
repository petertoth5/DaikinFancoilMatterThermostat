# Task specs

Written by `architect` from architecture **v0.3**, approved by the user on 2026-11-08 (Q1-Q10 answered with the recommendations; wiki: `concepts/firmware-architecture`). Spec-level choices answered by the user on 2026-11-09: automatic polling start after a clean boot silence check, normal USB power on site, all other listed choices accepted as written; follow-up answers the same day: commands typed during the boot silence check run before the first poll, polling stays off after an on-demand `mb silence` until `mb poll on`, `mb log` default on (006, 008). **Amended 2026-11-24, user decision E2** on the 002 S3 escalation: no esp-modbus at all, own minimal FC03-only RTU master (D7 and Q9 reversed); 002 split into 012/013/014. Implement one task per `firmware-dev` pass; after each: `build-verifier`, then `firmware-reviewer`. Bus-touching tasks (marked below) get an **independent `firmware-reviewer` review** of the spec result before the next task starts.

## Gate
- Released: **phase 1 (on-site read probe)** only, as a gate exception (Q8).
- Phase 2 (Matter read-only mirror) and phase 3 (Matter writes behind `CONFIG_DMT_BUS_WRITE`) specs are written **only after the filled phase-1 probe log** (task 008, exit items 1-11) is in `Knowledgebase/raw/` and captured into the wiki.

## Order (phase 1)
| # | Task | Depends on | Model | Bus-touching | Status |
|---|---|---|---|---|---|
| 001 | [Skeleton, Kconfig, bus-access lint, host-test runner](001-skeleton-kconfig-lint.md) | - | sonnet | yes (lint) | done (implemented and accepted 2026-11-09: firmware-reviewer accept after two rounds, build-verifier all checks pass; committed d9c4608); lint R1/R3/R4/R8 redefined by 013 |
| 009 | [`daikin_regs` register table, scaling, whitelists](009-daikin-regs.md) | 001 | sonnet | yes (read whitelist) | done (accepted 2026-11-24, committed e4f77d6) |
| 010 | [`reg_model` + `poll_sched`, health, `txn_log`](010-reg-model-poll-sched.md) | 009 | sonnet | yes (pacing) | done (accepted 2026-11-24 after amendment U1-U6: build-verifier PASS, firmware-reviewer APPROVE; committed 53e2c49) |
| 012 | [`mb_rtu` pure FC03 frame codec (CRC, builder, classifier)](012-mb-rtu-frame-codec.md) | 001 | sonnet | yes (frame builder, classifier) | done (accepted 2026-11-24: build-verifier PASS, firmware-reviewer APPROVE WITH MINORS, minors applied; committed 568ec8a) |
| 013 | [Lint update "no esp-modbus", ELF symbol check](013-lint-elf-check-no-esp-modbus.md) | 001, 012 | sonnet | yes (lint, ELF) | done (accepted 2026-11-24 as is: build-verifier PASS except host re-run not run, firmware-reviewer APPROVE WITH MINORS; committed fc5b50e) (amended 2026-11-24, user decision: status line) |
| 013 follow-up (lint) | [013 open follow-up: ROM/register UART TX bans, open minors](013-lint-elf-check-no-esp-modbus.md#open-follow-up-done-committed-9ca4517-amended-2026-11-24-user-decision) | 013 | sonnet | yes (lint) | done (accepted 2026-11-24 as is: build-verifier PASS, firmware-reviewer APPROVE WITH MINORS; committed 9ca4517; doc minors open) (amended 2026-11-24, user decision) |
| 014 | [`rs485_port` + `mb_link` read path over the UART](014-rs485-port-mb-link.md) | 009, 012, 013, 013 follow-up | sonnet | yes (first TX code) | done; firmware-reviewer APPROVE WITH MINORS; done (accepted 2026-11-24: build-verifier PASS incl. M2 guard proof, firmware-reviewer APPROVE; committed 987fbd1), remaining items moved to 006 and 008 (amended 2026-11-24, user decision: 014 review) |
| 006 | [`bus_task` poll loop, probe console, `app_main`](006-bus-task-console.md) | 014, 010 | sonnet | yes | done (accepted 2026-11-24: build-verifier PASS, firmware-reviewer APPROVE; committed b8ad00d) (amended 2026-11-24, user decision: 006 accepted) |
| 011 | [Fake slave, probe-log fixtures, end-to-end host tests](011-fake-slave-host-tests.md) | 010 | sonnet | yes (evidence) | done (committed 17825cb; acceptance recorded in 537200e) |
| 008 | [On-site probe checklist + measurement log (document)](008-p1-bringup-hil-checklist.md) | 006, 014 | sonnet | yes (procedure) | done (committed 4be04e3; acceptance recorded in 13b0591, phase 1 complete); spec finalised 2026-11-24 (Q-HW1: no scope, B.6/D.8b "not measured"; Q-HW2: flash/NVS DE run deferred to phase 2; outputs aligned to 006 b8ad00d; amended 2026-11-24, user decision: heap "not checked", item 6 as whole-transaction time, B.6.b hard stop; no open questions left) |

Phase 1 complete (008 committed 4be04e3, recorded in 13b0591). The probe log (008) is still to be filled on site; see 019 for the current next step.

Order and why (amended 2026-11-24): 012 first (pure, no lint impact); 013 next, because the current lint bans `uart_write_bytes` everywhere and 014 cannot build before it, and its tree scan should see the real `mb_rtu.c`; 014 after both; 006 last among the firmware tasks. The ELF check's required-symbol list starts empty in 013 and is filled by 006, because `--gc-sections` drops `mb_link_read` until `app_main` reaches it. 011 may run any time (needs only 010). 008 may be drafted early and is finalised after 006 and 014.

Escalations that stop the pipeline (user decision): 014 DE/RTS deviations (RTS not asserted on the TX path, DE high outside our transmit, mode-before-pin order impossible), no per-byte RX timing (end-of-frame rule), any need for line inversion or a lint relaxation; 008 boot silence activity on the bench or on site, `BADFRAME` without a slave on the bench (B.4), multimeter DE average near 3.3 V during `mb probe` on the bench (B.6.b; amended 2026-11-24, user decision), `link counters: n/a` still shown after the first `H` line (B.4, B.5, D.8a; amended 2026-11-24, user decision).

## Decisions 2026-11-24 on 012/013/014 (amended 2026-11-24, user decision)
- Gap bytes before a request (014 rule 2): counted and discarded, the request is still sent (default kept).
- `mb_link_get_counters` (`gap_bytes`, `faults`, `max_byte_interval_us`) shown in `mb status`: approved.
- No host test of `mb_link` with a fake `rs485_port` (D12 unchanged); refusal order is a code-inspection item in 014.
- Exception code 0x00 -> `BAD_FRAME` (012): approved.
- No `CONFIG_FREERTOS_HZ` change and no bench simulator task; the end-of-frame wait of about 20-30 ms at 100 Hz is a documented known limit (014 rule 4; amended 2026-11-24, user decision; was 10-20 ms).
- E2 stays the implementation; E1b (esp-modbus `==2.1.4`) is a documented fallback only, nothing of it is built: see 014 "Fallback E1b". A revert is a separate user decision.

## Seam rule (normative; amended 2026-11-24, user decision)
`mb_link.h` and its result semantics are the single seam of the link layer. Nothing above `mb_link` (`bus_task`, `main`, later Matter code) may include `mb_rtu.h` or `rs485_port.h` or depend on their types, constants or behaviour; `mb_link.h` declares its own config and counter types. Checked by grep in 014 (3i) and 006 (acceptance 2). This keeps an E1b revert confined to `components/mb_link/src/` plus the lint/ELF/build-config items listed in 014.

## Phase 2a (bus-independent Matter part; plan approved by the user 2026-11-24)
Gate amendment (user decision 2026-11-24, wiki architecture sec. 6 "Working mode and gate"): phase 2a may start before the probe log; phase 2b (real bus mapping) and phase 3 still wait for it. Separate IDF project `firmware/matter/`, no bus code; phase-1 files unchanged. `build-verifier` after each task; one `firmware-reviewer` review after 016 (S3).

| # | Task | Depends on | Model | Bus-touching | Status |
|---|---|---|---|---|---|
| 015 | [Matter skeleton: project, partitions, BLE commissioning, static EP1, bus guard](015-matter-skeleton.md) | phase 1 done | sonnet | no (guard only) | done (committed 9dbace6; reviewed with 016) |
| 016 | [Simulated register model + provisional read-only mapping, bridge, `sim` console](016-sim-model-readonly-mapping.md) | 015 | sonnet | no | done (committed 03dacf5; feature review and verification recorded in 2f932e7) |
| 017 | [Station-only Wi-Fi: force STA before `esp_matter::start`, no SoftAP](017-disable-softap.md) | 015, 016 | sonnet | no | done (committed 6b10c93; completion and STA-only bench result recorded in d63e73b). Approved by user 2026-11-25 (re-analysis requested); implement if fix unchanged. Re-analysed 2026-11-25: root cause corrected (driver default mode after `esp_wifi_init` with empty NVS, promoted to STA+AP by CHIP `EnableStationMode`; not old NVS); fix unchanged, guard log lines now name the mode in all cases; alternative C rejected by the user |

Order: 015 (step 0 is a stop condition: esp_matter from the registry only) -> 016 -> feature review.

## Phase 2b and OS6 control test (user decisions 2026-11-27)
Gate exceptions: 2b-P1 (2b-A before the probe log, bench only with A/B open) and W2 (019 specified and built before the probe log; on-site writes gated at run time and by checklist E.0). Wiki: architecture sec. 6 "Phase-2b plan" and OS6.

| # | Task | Depends on | Model | Bus-touching | Status |
|---|---|---|---|---|---|
| 018 | [Bus stack in the Matter image, read-only, shared console (2b-A)](018-bus-in-matter-readonly.md) | 006, 011, 014, 015, 016, 017 | sonnet | yes | **superseded by 020 (2026-11-28, PR14)**, not implemented; was paused (OS6); Part B (P4 backport) done in 019b (W11, f65f465) |
| 019a | [Console writes, pure part: FC06 codec, `write_guard`, poll_sched kinds, fake slave, lint/ELF modes](019-probe-console-writes.md) | 010, 011, 012, 013 | sonnet | yes (write logic, lint) | done (committed 2d8ec44, incl. A6 fix-up; amendments "019a review" recorded in 0075304) |
| 019b | [Console writes, target part: `mb_link_write`, `bus_write`, `mb write` console, write build variant, P4 race backport, checklist B.W/E](019-probe-console-writes.md) | 019a, 006, 014 | sonnet | yes (first FC06 TX code) | done (committed f65f465; review fixes B1-B4 applied; full `firmware-reviewer` review of 019a+019b GO; `build-verifier` all pass; host tests 201/0/0). **019 acceptance pending:** bench B.W run with the write image, then the on-site E run |

## Production: combined 2b+3 plan (user decisions PR1-PR14, 2026-11-28)
Wiki: architecture sec. 6 "Combined 2b+3 plan". One production image = Matter BUS image with writes (PR1); one site install (PR14). Specs written 2026-11-28 by `architect` and approved 2026-11-28: B1-B7 (020), V1-V9 (021a), R1-R3 (021b), P13 (022); **022 I1-I5 still open** (decisions listed at the end of each spec). Gate: open for 020, 021a, 022 (site logs in `raw/`, facts in the wiki); 021b spec written, its never-tested items (standby, season writes) are accepted by 022 section W at the first install.

| # | Task | Depends on | Model | Bus-touching | Status |
|---|---|---|---|---|---|
| 020 | [Matter BUS image: bus stack, real read mapping, Fan EP2 read, fixed end-of-frame window, `G` line](020-matter-bus-image-read-mapping.md) | 006, 011, 014, 015-017, 019 | sonnet | yes (`rs485_port` window, `bus_task`, boot order) | **done** `8a643a6` (reviewer GO); flashed on site 2026-11-28, commissioned in SmartThings, read checks passed; reviewer minors (1)-(4) open, (4) addressed by 023 |
| 021a | [Matter write policy, pure: intents, caps, verify-after-settle, inverse mapping, fake-slave burst tests](021a-matter-write-policy-pure.md) | 019a, 011 (part B: 020 Design 8 constants) | sonnet | yes (write logic, host only) | Part A **done** `8a643a6`; Part B on `wip/021b` `8aafafa` (reviewed with 021b) |
| 021b | [Matter write integration: PRE_UPDATE, intent path, SetpointRaiseLower, bus glue, guard modes](021b-matter-write-integration.md) | 020, 021a | sonnet | yes (first Matter FC06 path) | implemented `wip/021b` `8aafafa` (CONDITIONAL GO); fixes F1-F5 + F9 + m1 on `wip/021b-fixes` `9f5edea` (build-verifier PASS, reviewer GO); both images built by the user 2026-11-29 (guards `bus-write` / `bus`); **on-site flash + control tests postponed, not flashed**; hardware acceptance = 022 W; merge to main + tag v1.0.0 after acceptance (023 gate) |
| 022 | [Production install and acceptance checklist (document)](022-install-acceptance-checklist.md) | - (string re-sync after 021b) | haiku | yes (procedure) | spec approved for P13; **I1-I5 open**; checklist not yet written |

Order: 020 and 021a in parallel (021a part B after 020's mapping constants); 022 any time, re-sync after 021b; 021b after 020 + 021a. Build: `build/` production, `build_ro/` read-only fallback (= 020), `build_sim/` dev.

## Production track P1-P5 (user decisions PD1-PD13, 2026-11-30)
The wiki page is `concepts/productization`. Specs were written 2026-11-30 by `architect` and **approved by the user 2026-11-30**. The answers are recorded at the end of each spec: V1-V5 (023), F1-F6 (024), D1-D3 (025), H1-H4 (026), E1-E3 (027). All recommended defaults, except: 023 V1 as recommended with explicit numbers (`v1.0.0` tag on the 021b-fixes merge commit, first release `v1.0.1`, P2 = `v1.1.0`); 024 F1 `qrencode` approved for the label image only; 024 F3 commissioning data only, no device-info strings (narrows the wiki target settings, see 024 A1). Writers follow PD13:
- `firmware-dev` writes `firmware/` only;
- `product-dev` (`.claude/agents/product-dev.md`, created 2026-11-30) writes `production/`, `docs/` (except `docs/phase1-probe/`), `hardware/`, `enclosure/` and `CHANGELOG.md`; never `firmware/`.

Facts come from the wiki only, and unknowns are `TBD`. WireViz, OpenSCAD and `qrencode` (024 F1) are host tools for docs, CAD and labels only. No new IDF component.

| # | Task | Depends on / gate | Writer | Model | Bus-touching | Status |
|---|---|---|---|---|---|---|
| 023 | [P1 release packaging, board profile overlay, bin rename, `flash.sh`](023-release-packaging-board-profile.md) | 021b on-site acceptance + merge `wip/021b-fixes` + tag `v1.0.0` (PD10) | firmware-dev (A), product-dev (B) | sonnet | yes (pins move into the overlay; flashing gate) | approved 2026-11-30 (V1-V5); **gate closed** (021b on-site acceptance + merge + tag); build-verifier + full firmware-reviewer |
| 024 | [P2 factory data `fctry`, per-device codes, QR label, bench test plan](024-factory-data-qr.md) | 023; unit 001 only after 021b acceptance (PD12) | firmware-dev (A), product-dev (B) | sonnet | yes (boot order / early DE hold must stay unchanged) | approved 2026-11-30 (F1-F6; F3 = commissioning data only); **gate closed** (after 023); build-verifier + full firmware-reviewer |
| 025 | [P3 user, installer, commissioning, flashing docs; release notes + changelog templates](025-product-docs.md) | drafts now; final + re-sync after 024; hw-power values TBD | product-dev | sonnet | no (procedure; hard rules) | approved 2026-11-30 (D1-D3); draft pass **done** `bedc52b` (user / installer / commissioning / flashing guides, `production/RELEASE-NOTES.template.md`, `CHANGELOG.md`; orchestrator fact check of the installer hard rules: pass); user decision 2026-12-01: keep "today's code: 5 s" next to `TBD (024 T1.5)`; **final pass + re-sync open** (after 023 / 024, and 022 approval: `docs/production/install-checklist.md` does not exist yet) |
| 026 | [P4 hardware pages, BOM move, wiring tables + WireViz, measurement worksheet](026-hardware-bom-wiring.md) | partial now; final after the user's measurements + hw-power decision + MAX3485 choice | product-dev | sonnet | no (docs; pin table safety-relevant) | approved 2026-11-30 (H1-H4); partial pass **done** `abd6f55` (BOM `git mv` + pages + worksheet) + `8f75523` (rendered SVGs); orchestrator check of pin tables / YAML vs wiki s4 / s8: pass; firmware-reviewer H3 read: approved for a builder, should-fixes and nits applied; acceptance 1 and 3 met; **final pass open** (gated: the user's measurements in `docs/hardware/measurement-worksheet.md` + hw-power decision + MAX3485 choice) |
| 027 | [P5 parametric OpenSCAD enclosure + print/test acceptance](027-enclosure.md) | 026 final + hw-power location (scope re-check at the gate) | product-dev | sonnet | no | approved 2026-11-30 (E1-E3); **gate closed** (skeleton draft allowed); user print/fit acceptance |

Order:
1. 025 drafts and 026 partial may start now (`product-dev` exists). **Done** (025 `bedc52b`; 026 `abd6f55`, `8f75523`).
2. 023 after the gate.
3. 024 after 023.
4. 025 re-sync after 024.
5. 026 final after the measurements.
6. 027 last.

## Retired (files kept as short notes so numbering and history stay clear)
- 002 esp-modbus master spike / `mb_link` (2026-11-24, user decision E2 on escalation S3) -> replaced by 012 (`mb_rtu`), 013 (lint + ELF check), 014 (`rs485_port` + `mb_link`); spike evidence in `docs/spikes/002-esp-modbus.md`; the esp-modbus route survives only as the documented fallback E1b in 014 (amended 2026-11-24, user decision)
- 003 `rtu_sniff` (v0.3, 2026-11-08) -> was replaced by 002, now by 012/014
- 004 `bus_monitor` (v0.3) -> replaced by 010
- 005 `rs485_rx` (v0.3) -> was replaced by 002 (`rs485_port`), now by 014
- 007 replay fixtures (v0.3) -> replaced by 011

## Bus-safety rules, restated (architecture section "3. Bus-safety rules", amended 2026-11-24, user decision E2)
1. Node = sole Modbus master on EKWHCTRL1 "A A B B -"; "+ A B -" and CP are never touched.
2. FC03 only in phase 1: the function code is fixed inside `mb_rtu_build_fc03` and function-code bytes exist only in `mb_rtu` (012); addresses 1..247, never broadcast, checked in `mb_link_read` before any port access; registers from the `daikin_regs` read whitelist (qty 1 automatic, 1-4 manual); no write source exists (`CONFIG_DMT_BUS_WRITE` default n, build fails if set).
3. Boot silence check (5 s) and on-demand `mb silence` (default 60 s): any activity -> latched refusal to transmit until reboot. After a clean boot check polling starts automatically (first frame about 5 s after power-up; user decision 2026-11-09); `mb poll off` / `mb poll on` stop and resume it.
4. Pacing: one transaction at a time, >= 100 ms gap, 500 ms timeout, 1 retry on timeout/CRC (none on exception), exception 02 -> register unsupported until reboot, DEGRADED on 1-4 and OFFLINE after 5 consecutive failures, then only reg 000 every 30 s; `mb poll off` stops all automatic traffic. The link layer has no retries of its own; a port fault closes the link until `mb silence` or reboot (014).
5. Transceiver held in receive: DE GPIO a plain output at 0 whenever the UART driver is not installed (level written before the output is enabled; never `gpio_reset_pin`); while installed DE = RTS, high only while our 8-byte request is sent (`uart_set_mode` before `uart_set_pin`); 10 kOhm pull-down covers reset/boot (D8).
6. Enforcement: `tools/check_bus_access.py` (+ `--self-test`) on every build: no esp-modbus identifiers, headers or manifests anywhere; `uart_write_bytes` only in `components/rs485_port/src/`; FC bytes only in `mb_rtu`. `tools/check_elf_symbols.py` (+ `--self-test`) post-build: no `mbc_` / `mbm_` / `mbs_` / `mb_link_write` symbols; `mb_link_read` and `mb_rtu_build_fc03` required from 006 on.
