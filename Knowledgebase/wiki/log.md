# Wiki Log

Append-only. Format: `## [YYYY-MM-DD] <capture|sync|lint> | <subject>`

## [2026-11-01] init | wiki structure created
Raw files present, not yet ingested:
- EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf
- EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf

## [2026-11-01] capture | both N420384A PDFs
Text extracted with pdftotext (figures/diagram bits not visually checked).
Created: sources/n420384a-english, sources/n420384a-modbus-rtu; concepts/{modbus-rs485-link,register-map,flag-registers,web-restriction-flags,device-addressing}; entities/{ekrtctrl1,ekwhctrl1,ekwhctrl0,inn-fr-b32}.
Open conflicts: +AB- vs +BA- polarity label; 500 m/50-unit limit only in file 1; S1 grid switch only in file 2.

## [2026-11-02] capture | project-brief.md
Created: sources/project-brief; concepts/{project-goal,bus-topology,dev-environment}; entities/{esp32-s3-wroom-1,max485}. Dev-env page also records local host inspection and registry facts (external, flagged).
Open: IDF version, broken ~/.espressif install, bus master/tap point, MAX485 module details.

## [2026-11-02] capture | dev environment
Updated concepts/dev-environment: ESP-IDF v6.0.2 installed, old install removed, firmware/ skeleton builds.

## [2026-11-02] capture | MAX485-M_EN_10035508.pdf
Read visually (18 PDF pages; p1 Hestore cover). Created sources/max485-datasheet. Updated entities/{max485,esp32-s3-wroom-1}, concepts/bus-topology, index.
Findings: 5 V supply; RO output 5 V level vs ESP32-S3 3.3 V (level shift, inferred); datasheet is chip-only, module board details still unknown.

## [2026-11-02] sync | no changes needed
4 raw files, 4 source pages; no raw file new, changed (mtime not newer than `updated`) or missing. All wiki pages are in index.md, no broken links, no orphans, every `sources:` entry resolves to an existing raw file.

## [2026-11-02] lint | fixes applied
Recorded INN-FR-B32 location conflict (brief: in fancoil vs manuals: in wall panels) on entities/inn-fr-b32 and concepts/bus-topology; marked bus-termination assumption (inferred); refreshed `updated` on 3 pages; completed `sources:` on esp32-s3-wroom-1 and bus-topology. No contradictions otherwise; external registry/local-install facts left as flagged.

## [2026-11-02] sync | user decisions recorded
Second-master decision (bus-topology), Matter-mapping approval and development gate (project-goal), both from user statements in the session, not raw.

## [2026-11-07] capture | 20261107_192127.jpg
User photo of the MAX485-M module, read visually by `datasheet-reader` (image). Created sources/max485-module-photo. Updated entities/max485 (it is a breakout board; RO/RE/DE/DI header, separate DE/RE; R7 "121" = 120 Ω likely termination; U1 marking and supply voltage undetermined), sources/max485-datasheet, concepts/bus-topology, index.
Open: U1 marking, right-header/terminal labels, resistor codes, underside, A–B resistance and bias measurement, D1.

## [2026-11-07] sync | user answers + visual verification of p4/p5
User answers (session statements, not raw) recorded on concepts/bus-topology, concepts/modbus-rs485-link, entities/ekwhctrl1, entities/inn-fr-b32: tap on EKWHCTRL1 "+ A B -" port; role = passive monitor, master only on Matter commands (refines 2026-11-02 second-master decision); no slave address needed; user-checked label "+ A B -" (source conflict kept, resolved for this installation); INN-FR-B32 location still unknown. New conflict: manual puts the fancoil link on EKWHCTRL1 "A A B B -", user says "+ A B -" (entities/ekwhctrl1, bus-topology).
concepts/flag-registers rewritten from `datasheet-reader` visual check (PDF images p4/p5, both files): STAT positions verified, full STAT/ALR_STAT tables, OUT/STAT INN-FR-B32-only, 300 s master timeout. New conflicts: ALR_STAT bit 8 "SW GRL" vs "GRID", bit 11 "2 AIR M5" vs "2 AIR M4". Source pages note p4 wording difference ("e" vs "and", pdftotext check).

## [2026-11-07] sync | user follow-up: termination, fancoil port
User statements (session 2026-11-07, not in raw). (1) MAX485-M has no on-board 120 Ω, user bought one separately: recorded as conflict with the photo inference "R7 = termination" on sources/max485-module-photo and entities/max485; user statement wins, R7 role/code reading unexplained; R7-removal warning dropped (entities/max485, concepts/bus-topology). (2) Existing bus termination unknown, to be measured on-site: new open item 3 on concepts/bus-topology (incl. placement of the separate 120 Ω). (3) Fancoil pair physically on EKWHCTRL1 "+ A B -": item 1a resolved for this installation by user observation, manual p3 statement kept (concepts/bus-topology, entities/ekwhctrl1). index summaries updated.

## [2026-11-07] sync | no changes needed
Full reconcile of raw/ (5 files) against wiki/sources/ (5 pages): every raw file has a source page, no raw mtime newer than its source page's `updated`, no vanished raw files. All front-matter `sources:` entries across 19 pages resolve to existing raw files. index.md lists all 19 pages; all [[...]] and relative links resolve (0 broken); no orphans (each page has at least one inbound link besides index.md). No pages edited.

## [2026-11-07] lint | fixes applied
User-approved fixes H1, H2, M1–M7, L1–L4. Evidence for H1/H2/M2/M7: `datasheet-reader` visual check of both N420384A PDFs (pages rendered as images at 200/400 dpi; PDF page = printed page).
- H1: entities/ekwhctrl1 rewritten: "+ A B -" = "Serial connection for fancoil" (legend B), "A A B B -" = "ModBus RTU Serial Connection" (legend A), p3. Earlier wiki had the roles reversed; the "source vs user" fancoil-port conflict is withdrawn on ekwhctrl1 and concepts/bus-topology (user wiring agrees with the manual). p3 lower diagram recorded (daisy chain "RS485", 120 Ω, no star; item-2 "CP" label on "A A B B -" kept as printed).
- H2: entities/inn-fr-b32 rewritten: fancoil control PCB in the appliance's electrical box, = N540022B in the p2/p3 figures (terminal-label comparison, inferred, high confidence). Location conflict (log 2026-11-02) resolved: manual agrees with the brief; PCB-label check optional. bus-topology item 0 and entities/ekrtctrl1 wording updated; index summaries updated.
- M1: bus-topology: 120 Ω termination required (Daikin p3; both ends per MAX485 datasheet p13); node terminates only at a line end (inferred).
- M2: modbus-rs485-link, bus-topology Q5, index: no EKWHCTRL1 polarity conflict ever existed; EKRTCTRL1 +AB-/+BA- legend conflict stays unresolved; new open item Daikin A/B vs MAX485 A/B mapping.
- M3: bus-topology: master-timeout legend quoted; STAT only on INN-FR-B32. M4: concepts/project-goal: dev env + agents done, node role added. M5: 2026-11-02 second-master bullet marked superseded. M6: register-map, sources/n420384a-modbus-rtu: "values identical; wording differences listed". M7: flag-registers ALR_STAT bit 11 legend quoted, visually verified (table "2 AIR M5" conflict kept).
- L1: inn-fr-b32 `sources:` + project-brief.md. L2: max485, sources/max485-datasheet: p13 nuance (characteristic impedance at both ends; 120 Ω from figures). L3: inn-fr-b32 "most motor-speed registers (210–215)". L4: index.md and log.md intentionally have no front matter (catalog/log convention).
- Q4 F1/F2 extra differences added to both N420384A source pages (EKRTCTRL1 legend-only +BA-, contact/consent output, Italian p2 bullet, "parità=nessuna"). modbus-rs485-link `sources:` + MAX485 datasheet.
New open questions: (a) is the "+ A B -" fancoil link Modbus RTU 9600 8N1 (likely, inferred; sniff); (b) who is master there; (c) tap point "+ A B -" vs the apparently unused EKWHCTRL1 Modbus port "A A B B -" (design decision, ask user whether anything is connected); (d) p3 item-2 "CP presence contact" label on "A A B B -"; Daikin A/B vs MAX485 A/B mapping.
Check after fixes: 19 pages, 0 broken links, 0 orphans, all pages in index, front matter complete, all `sources:` resolve to raw files.

## [2026-11-07] sync | firmware architecture approved
User decisions (session 2026-11-07, not in raw): accepted architecture v0.2 recorded as new concepts/firmware-architecture (architect base text + orchestrator corrections A–I from v0.2: single compile-time TX gate `CONFIG_APP_BUS_TX`, no runtime TX enable; Thermostat/Fan mapping; P3 outline; GPIO; commissioning; D1–D15). External facts (registry, esp-modbus v2.1.4 source, IDF, CHIP data_model, Modbus spec) labelled as such. Superseded: v0.1 "Kconfig + NVS" TX enable. Linked from index, concepts/project-goal (architecture done, Tasks pointer: P1 specs 001–008), concepts/bus-topology (firmware plan: items 1/1b/4/5 measured in P1, 3/3a in tasks/008), concepts/dev-environment (approved components), entities/esp32-s3-wroom-1 (GPIO). Open user points: extra zero-TX lint names, F1/F2, RX GPIO placeholder, hardware items.

## [2026-11-08] sync | tap point changed to A A B B -, redesign ordered
User decision (session 2026-11-08, not in raw; no raw files changed): the new node connects to the EKWHCTRL1 "A A B B -" ModBus RTU port, not the "+ A B -" fancoil link (user quote recorded on concepts/bus-topology). Agrees with the manual p3 legend A/B (visually verified earlier by `datasheet-reader`). Redesign ordered.
- concepts/bus-topology: banner + new 2026-11-08 section; 2026-11-07 tap-point answer (Q1) and "Firmware plan" paragraph marked superseded (text kept); role Q2 marked pending user re-confirmation; open items re-evaluated: 1, 1b reframed for "A A B B -", 2 and 4 to be re-evaluated in redesign, 3 now concerns the "A A B B -" segment, 5 reframed, 6 DECIDED, 7 flagged more relevant, new 8 (role); new question: anything else on "A A B B -"?
- entities/ekwhctrl1: "This installation" gets the 2026-11-08 decision; (c) resolved; (d) flagged; (a)/(b) to be re-evaluated.
- concepts/firmware-architecture: status note at top, v0.2 superseded for the tap point, v0.3 pending; body unchanged.
- concepts/project-goal: redesign in progress, P1 specs 001–008 on hold.
- index.md summaries updated for the four pages.

## [2026-11-08] sync | A A B B - port facts, sole-master role, staged phasing
No raw files added or changed. Inputs: user answers (session 2026-11-08, not in raw) and `datasheet-reader` visual check of both N420384A PDFs (all pages rendered as images, p3 at 600 dpi; PDF page = printed page).
- User: manual read = one of the two N420384A PDFs in raw; nothing connected to "A A B B -"; node = SOLE Modbus master on "A A B B -" (FC03 polling, FC06 only on Matter commands), supersedes the 2026-11-07 "passive monitor" role (text kept, marked); staged phasing read probe -> read-only mirror -> writes, write code compiled out until phase 3; "-AB+" = "+ A B -" (removed the "(inferred)" mark).
- concepts/bus-topology: new second-round section; items 1/1b/2/3/4/5/7 rewritten (arbitration no longer applies, inferred; termination/cabling ambiguity; CP block resolved, new "-" shared GND sub-question); items 6/8 answered; phase-1 [P1] questions; manual-facts summary.
- entities/ekwhctrl1: "A A B B -" facts section (6-way block, not-stated list, slave inferred with p1/p3/p6 quotes, daisy-chain inferred); 120 Ω only on fancoil chain; (c)/(d) resolved; new (e) phase-1 checks.
- concepts/modbus-rs485-link: serial settings quoted, port not named, FC03 quantity>1 not stated; cabling rules ambiguity added; "new third node on this bus" marked superseded.
- concepts/device-addressing: fixed "up/down" -> [+]/[—] keys; reg 200 note; p7 quote; port not stated.
- concepts/register-map: p4 scope quote, star list checked (no mismatch), 230/234 inconsistency, starred-via-panel inference, p4/p5/p6 quotes.
- concepts/flag-registers: 300 s timeout re-assessed (not evidence about "A A B B -", inferred low-medium); old "bus-design relevance" line marked superseded; PRG bits 8–15 quote.
- concepts/web-restriction-flags: persistence quote, FLAG 1 "(247.0)" typo in both files, FLAG 7 wording, setpoint quote.
- concepts/firmware-architecture: status note extended (role and phasing re-decided, v0.3 being drafted). concepts/project-goal: role, phasing, gate.
- sources/n420384a-english, sources/n420384a-modbus-rtu: re-check facts and F1/F2 differences (500 m/50 units omitted, 218/219 wording, "SET+ e SET-").
- index.md summaries updated.

## [2026-11-08] sync | firmware architecture v0.3 approved
No raw files added or changed. User decision (session 2026-11-08, not in raw): architecture v0.3 approved, Q1–Q10 all answered with the architect's recommendation (Q1 DE + /RE tied to RTS, 10 kΩ pull-down; Q2 233 = 0 without STAT -> last explicit season, default Heat, console flag; Q3 timing defaults; Q4 boot silence check; Q5 247 read-only; Q6 address Kconfig default 1 + RAM override, no scan; Q7 write caps; Q8 gate exception for stage-1 specs; Q9 esp-modbus ==2.1.4; Q10 D3/D4 re-approved).
- concepts/firmware-architecture: rewritten as v0.3 with sections 1–8 (phases and probe exit criteria 1–11, components and threading, bus-safety rules, hardware wiring, Matter mapping, decisions D1–D22, task impact, open items); v0.2 Matter mapping details, commissioning D11, GPIO avoid list, console rule and D14 merged in; v0.2 reduced to a "Superseded v0.2 (2026-11-07)" table. Conflict recorded: reg 200 range 1–255 (manual) vs Modbus 1..247 (external). Two gaps flagged as open (CONFIG_UART_ISR_IN_IRAM; 233 = 0 with STAT bits both/neither set).
- concepts/project-goal: v0.3 approved, stage-1 specs being written, gate open for stage 1 only.
- concepts/bus-topology: banner, new "Firmware plan v0.3" section (D1 hard rule, Q8 gate exception, probe items -> open items mapping, inferred); v0.2 plan section renamed.
- concepts/dev-environment: esp-modbus use per v0.3 (v0.2 use marked superseded).
- entities/ekwhctrl1: redesign pointer -> v0.3 approved.
- index.md summaries for firmware-architecture, project-goal, bus-topology, dev-environment.

## [2026-11-09] sync | stage-1 detail decisions
No raw files added or changed. User decisions (session 2026-11-09, not in raw) on the architect's stage-1 detail questions: polling starts automatically after a clean 5 s boot silence check (architect proposed waiting for a console command); `mb poll off/on` remain, probe/manual reads work while stopped without retry and without changing health; site power = normal USB (architect proposed battery laptop / USB isolator; declined), GND-to-"-" measurement rule unchanged. Accepted architect details: `mb addr <1-247>` (RAM-only, D19), `mb log on|off`; DEGRADED = 1–4 failures, OFFLINE at 5; exceptions other than 02 no retry, 60 s backoff, not counted toward OFFLINE; stale = 3 × group period (15 s / 180 s); stricter bus-access lint; no write file in phase 1 (gate on fails the build until phase 3); host fake slave at the `poll_sched` link-function seam; Kconfig safety-cap ranges; GPIO defaults TX 5 / RX 4 / DE 6; `CONFIG_UART_ISR_IN_IRAM=y` kept; new risk unbiased idle line tripping the silence check.
- concepts/firmware-architecture: new section 6 subsection "Stage-1 detail decisions (user, 2026-11-09)"; sections 1–4 adjusted where v0.3 text contradicted (console commands, fake-slave seam, ISR in IRAM, Kconfig caps, health/exception/stale rules, fallbacks, lint, write gate, GPIO defaults, site power); section 7 status (specs ready, 002 file renamed, old pointer to `git rm`); section 8: ISR gap resolved, panel LV isolation open, idle-bias risk, two lint details not restated (esp-modbus header location, `uart_set_loop_back`).
- concepts/project-goal: stage-1 specs ready, adjusted to the detail decisions.
- index.md summary for firmware-architecture.
- Noted, not edited (tasks/ is architect-owned): `tasks/README.md` rule 3 still says polling is off after boot until `mb probe` / `mb read` / `mb poll on`, contradicting the 2026-11-09 decision.

## [2026-11-09] sync | boot window, mb silence, mb log default
No raw files added or changed. User answers (session 2026-11-09, not in raw) plus the approved spec `tasks/001-skeleton-kconfig-lint.md` (read only, not edited).
- concepts/firmware-architecture: section 6 "Stage-1 detail decisions" gains three rows: console commands typed during the 5 s boot silence check run before the first poll (`mb poll off` / `mb addr N` stop or redirect the first frame), approved; `mb silence <s>` leaves polling off after a passed check until `mb poll on` (differs from boot), approved; `mb log` default ON from power-up (architect proposed off, user chose on). Section 2 console row and section 3 fallbacks updated accordingly; status note extended.
- concepts/firmware-architecture section 3 lint text rewritten as a summary of R1–R8 citing the task-001 spec; the two section-8 lint open questions resolved: R3 esp-modbus master/common headers only in `components/mb_link/src/` (`esp_modbus_slave.h` nowhere, R2); R4 `uart_write_bytes*`, `uart_tx_chars`, `uart_set_rts`, `uart_set_dtr`, `uart_set_loop_back`, `uart_set_line_inverse`, `_uart_set_pin*` banned everywhere.
- index.md summary for firmware-architecture.
- The 2026-11-09 note about `tasks/README.md` rule 3 (polling off after boot) is fixed by the architect (checked by wiki-keeper: rule 3 now says polling starts automatically after a clean boot check).

## [2026-11-24] sync | task 009 accepted
No raw files added or changed. Session implementation facts (verified build/test output, not in raw).
- Task 009 `daikin_regs` implemented by `firmware-dev` (sonnet) as a pure C99 component (`firmware/components/daikin_regs/`, 32-row table + write_mask, host tests in `test_host/`, added to host REQUIRES); accepted by `firmware-reviewer` (APPROVE, 1 MINOR on overflow-check precision) and `build-verifier` (target 0 warnings; 26/26 host tests; lint self-test + scan clean).
- Two pre-existing skeleton bugs from task 001 found and fixed in-session: wrong bounds-macro struct ordering (every row's bounds were bogus) and a uint16 overflow-check bug in `daikin_regs_read_allowed`; test expected table corrected independently.
- MINOR follow-up applied same session (firmware-dev, haiku): overflow threshold changed to `>= 0x10000u` (`>=`, justified deviation from reviewer's suggestion); re-verified (build/host-tests/lint clean).
- Nothing committed; nothing pushed. Working tree carries the edits.

## [2026-11-24] sync | task 009 committed and pushed
Two commits pushed to origin/main: firmware component + host REQUIRES edit; wiki + RESUME updates. Working tree clean (untracked `.vscode/` and `ProjectDefinitionPrompt.txt` intentionally not committed).

## [2026-11-09] sync | task 001 accepted, session end
No raw files added or changed. Session implementation facts (verified build/test output, not in raw): task 001 implemented by `firmware-dev`, accepted 2026-11-09 after two review rounds (`firmware-reviewer` accepted, `build-verifier` all checks pass); committed in the session-end commit with the amended spec 001.
- concepts/firmware-architecture section 7: 001 done, 009 next; open minor (self-test lacks explicit `^= -= *= /= %= >>=` cases).
- concepts/project-goal: tasks line, 001 done, 009 next.
- concepts/dev-environment: new "Host build facts" section (`idf.py --preview set-target linux`, `libbsd-dev` needed, user action pending; esp-clang/clang-tidy not installed; lint stdlib Python on every build); open question 3.
- index.md summaries for project-goal, dev-environment, firmware-architecture.

## [2026-11-24] sync | task 010 decisions U1-U4
No raw files added or changed. User decisions (session 2026-11-24, not in raw) and session implementation facts (verified build/test output, not in raw).
- Task 010 (`reg_model` + `poll_sched` + `txn_log`) implemented by `firmware-dev`; `build-verifier` PASS (esp32s3 target 0 warnings; host tests 85/0 failures/0 ignored; lint + 82-case self-test clean; deps registry-only; clang-tidy skipped, not installed); `firmware-reviewer` APPROVE WITH MINORS (no blocker/major). Not yet accepted, not committed.
- concepts/firmware-architecture: new section 6 subsection "Task 010 detail decisions (user, 2026-11-24)" with U1–U4; section 3 "Read errors and health" and "Fallbacks" adjusted (manual read while OFFLINE, other exceptions not unsupported in `reg_model`, exc 02 on RETRY = unsupported, `mb poll on` no-op unless STOPPED, `mb addr` reset); section 7 update (009 done, 010 status); header addendum.
- concepts/project-goal: tasks line (009 done, 010 status).
- index.md summaries for project-goal and firmware-architecture.

## [2026-11-24] sync | task 010 decisions U5-U6, spec 010 amended
No raw files added or changed. User decisions (session 2026-11-24, not in raw): U5 and U6 are architect proposals confirmed by the user. Spec `tasks/010-reg-model-poll-sched.md` amended by the architect (read only here, not edited by the wiki-keeper).
- concepts/firmware-architecture: header addendum and section 6 "Task 010 detail decisions" intro updated (U1–U6, spec amendment done incl. reviewer minors: `reg_model_set_exception`, txn_log enum bounds check, mixed-kind gap soak test); rows U5 (HEALTH exc 02 on 000 = failed read, not unsupported) and U6 (completion for old address after `mb addr` = statistics and `last_end` only; `bus_task` calls `set_addr` only between `poll_step` calls) added; section 7 status: amendment done, firmware-dev (sonnet) follow-up in progress, then build-verifier + firmware-reviewer re-check.
- index.md summary for firmware-architecture updated (U1–U6).
- Not changed, flagged: concepts/firmware-architecture section 3 "Read errors and health" still says "Exception 02 -> register unsupported" without the HEALTH exclusion of U5 (U3/U5 keep HEALTH out of the unsupported rule); concepts/project-goal and its index summary still say the spec amendment is pending.

## [2026-11-24] sync | task 010 accepted
No raw files added or changed. Session implementation facts (verified build/test output, not in raw; nothing committed).
- Task 010 (`reg_model` + `poll_sched` + `txn_log`) amended and re-worked by `firmware-dev` (sonnet) after the spec amendment U1–U6 and reviewer minors: `reg_model_set_exception`, `poll_sched` start no-op unless STOPPED, RETRY in rule 6, rule 12 address mismatch, txn_log enum bounds, tests for U1–U6, rule 12, sweep end and a 2 h mixed-kind gap soak.
- `build-verifier` re-check PASS: esp32s3 fresh build 0 warnings; host tests 100 Tests, 0 Failures, 0 Ignored, exit 0; bus-access lint and 82-case self-test clean; no `esp_`/FreeRTOS includes; dependencies registry-only; clang-tidy SKIPPED (not installed).
- `firmware-reviewer` re-review: APPROVE, no findings of substance. FYI, no change: `mb poll off` then `mb poll on` from OFFLINE restarts polling immediately (consequence of U4, bounded by the 5-failure re-entry).
- Task 010 accepted 2026-11-24.
- Open hygiene minor: host build prints 4 CMake `component_validation` warnings because `firmware/test/host/main/CMakeLists.txt` globs component `test_host` sources into main (pre-existing pattern from 009, cosmetic). Known: `idf.py set-target linux` needs `--preview`.
- concepts/firmware-architecture: section 3 "Read errors and health" exception-02 line now states its scope (POLL/RETRY/SWEEP/MANUAL qty 1, not HEALTH; U3, U5); section 7 status: 010 done, 002 next.
- concepts/project-goal: tasks line (001, 009, 010 done; 002 next); index summary no longer "amendment pending".
- index.md summaries for project-goal and firmware-architecture updated.

## [2026-11-24] sync | task 010 committed and pushed
Two commits pushed to origin/main: `53e2c49` (firmware: reg_model, poll_sched, txn_log, host REQUIRES) and `6623c43` (spec 010 U1-U6 amendment, tasks/README, wiki, RESUME). Working tree clean (untracked `.vscode/` and `ProjectDefinitionPrompt.txt` intentionally not committed).

## [2026-11-24] sync | task 002 S3 decision E2
No raw files added or changed. User decisions (session 2026-11-24, not in raw) and task-002 spike facts (project evidence: `docs/spikes/002-esp-modbus.md`, source reading of esp-modbus 2.1.4 / IDF v6.0.2, verified by `firmware-reviewer` and the orchestrator; not a raw source).
- Spike stopped at S3: exception, CRC/malformed and CRC-valid wrong-byte-count replies all -> `ESP_ERR_INVALID_RESPONSE`, exception code dropped; timeout distinguishable; frames <= 3 bytes dropped -> timeout. S5: RTS drives DE (low idle, high TX); pin order set_mode before set_pin; DE re-drive after driver delete. Other esp-modbus findings kept as history. 2.1.4 = latest registry version (fetched 2026-11-24, external).
- User: E2 (own FC03-only RTU master: pure `mb_rtu`, `rs485_port` owns UART, `mb_link` API unchanged); E1a/E1b/E3 rejected; D7 and Q9 reversed; registry-only rule: own code compliant; lint/ELF without esp-modbus (`uart_write_bytes` only in `rs485_port/src/`, FC bytes only in `mb_rtu`, ELF forbids `mbc_`/`mbm_`/`mbs_` and `mb_link_write`); 002 split into three tasks (architect writing specs); DE safety rules added to inspection checklists.
- concepts/firmware-architecture: header addendum, Tags (project evidence), Q9 note; section 2 (components `mb_rtu`/`mb_link`/`rs485_port`, Modbus layer E2 with superseded D7 text kept, dependencies, threading); section 3 (silence check wording, E2 lint/ELF change, ELF note); section 4 (DE = RTS resolved, pin order, re-drive); section 6 (D7/D7b/D17 rows, new subsection "Task 002 spike decisions", D19 conflict under own heading); section 7 (002 stopped, three replacement tasks); section 8 (esp-modbus item closed, two new risks).
- concepts/dev-environment: esp-modbus removed from approved components (history kept), registry-only interpretation for own code, open question 2 note.
- concepts/project-goal: tasks line. index.md summaries for project-goal, dev-environment, firmware-architecture.
- Not changed: entities/max485, concepts/modbus-rs485-link (neither states the DE/RTS mechanism).
- Discrepancy recorded on firmware-architecture section 6: spike says "no side channel" for the exception code; review names a received-frame debug log (`mb_master.c:610-611`) as a fragile side channel.

## [2026-11-24] sync | E1b fallback, 012-014 spec answers
No raw files added or changed. User decisions (session 2026-11-24, not in raw) and session facts (architect specs, not committed).
- E2 confirmed after a pros/cons review; E1b (esp-modbus ==2.1.4, every invalid reply = BAD_FRAME, exc_code 0, retry once, counts toward OFFLINE) kept as documented, unbuilt fallback; revert = separate user decision; `mb_link.h` is the single seam; losses under E1b listed (D21 exc 02 detection, U2/U3/U5 codes, probe items 4/5); revert reference `docs/spikes/002-esp-modbus.md`. Earlier same-day text listing E1b as rejected corrected (history noted).
- Answers to spec questions: gap bytes counted and discarded, request still sent; `mb_link_get_counters` (gap bytes, faults, max inter-byte interval) in `mb status`, used by 008 D.8a; `mb_link` host test with fake `rs485_port` rejected (code inspection instead); exception code 0x00 -> BAD_FRAME; rejected CONFIG_FREERTOS_HZ=1000 (10-20 ms frame-end window known limit) and a bench slave-simulator task.
- `.claude/agents/architect.md` and `orchestrator.md` corrected by the orchestrator (user-approved) to "sole master on the EKWHCTRL1 'A A B B -' port" (D1).
- Specs 012 (`mb_rtu`), 013 (lint/ELF, before 014), 014 (`rs485_port` + `mb_link`) ready; 002 retired note; 006/008/010/001/README amended by the architect. Order 012 -> 013 -> 014 -> 006 -> 008, 011 any time; all sonnet; independent firmware-reviewer review for 012/013/014. Lint compound-operator minor scheduled in 013.
- concepts/firmware-architecture: header addendum; section 2 (mb_link counters, Modbus layer: E1b fallback, task files); section 3 (gap bytes, FREERTOS_HZ, exc 0x00, lint/ELF task 013); section 6 (E2 row, new rows E1b..Task order); section 7 (status, table 002 retired + 012/013/014, order); section 8 (inter-byte timing risk corrected from INN-FR-B32 to the answering slave on "A A B B -", orchestrator wording error; E1b fallback note).
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture.

## [2026-11-24] sync | measured flag; specs 012-014 committed
User decision (session 2026-11-24, not in raw): keep the `measured` flag in `mb_link_counters_t` (architect proposal, approved). No raw files changed.
- Commits (pushed to origin/main): `3310030` (specs 012-014 + spike report `docs/spikes/002-esp-modbus.md`), `895d7ee` (wiki: S3 decision E2, E1b fallback, spike facts), `236f047` (`.claude/agents/architect.md` and `orchestrator.md` fix: sole master on "A A B B -", D1).
- concepts/firmware-architecture: section 6 "Task 002 spike decisions" new row "Seam types and `measured` flag" (`mb_link.h` own `mb_link_port_cfg_t` and `mb_link_counters_t`, no `rs485_port.h` include, seam rule spec 014; E2 `measured = true`; E1b `measured = false`, zeros, `mb status` prints `link counters: n/a`); section 2 `mb_link` row points to it.
- index.md summary for firmware-architecture updated.

## [2026-11-24] sync | task 012 accepted
No raw files added or changed. Session facts (task 012 implementation and review, verified output, not in raw; not committed).
- Task 012 (pure `mb_rtu`, `firmware/components/mb_rtu/`, host REQUIRES in `firmware/test/host/main/CMakeLists.txt`) implemented by `firmware-dev` (sonnet). `build-verifier` PASS: esp32s3 fresh build 0 warnings; host tests 118 Tests, 0 Failures, 0 Ignored; bus-access lint rc 0, self-test 82 ok; no esp_/FreeRTOS/driver includes; registry-only, no esp-modbus; clang-tidy SKIPPED (not installed).
- `firmware-reviewer`: APPROVE WITH MINORS. Independent ASan/UBSan build: builder (1, 0, 1) gives `01 03 00 00 00 01 84 0A`; CRC vectors 0x4B37 / 0x1241; t3.5 at 9600 = 4011 us; 3M random-frame fuzz clean.
- Minors: (a) `val == NULL` moved to the caller-error rule (BAD_FRAME, after TIMEOUT), spec 012 rule 2 amended; (b) 19201 -> 1750 t3.5 test; both applied by `firmware-dev` (haiku), re-verified 118/0/0, 0 warnings, lint rc 0. (c) `mb_rtu_fc03_reply_len` does not validate qty: spec 014 amended (reply-length adapter in `mb_link` maps UNKNOWN and > `MB_RTU_MAX_REPLY_LEN` to "more"; rx buffer `MB_RTU_MAX_REPLY_LEN + 1` with write guard; acceptance 3k).
- Task 012 done, accepted 2026-11-24, not committed. Next: 013, then 014, 006, 011, 008.
- concepts/firmware-architecture: section 2 `mb_rtu` row; section 7 update paragraph, table rows 012/013/014, order line.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture.
- Not changed: `tasks/` (spec 012/014 amendments and `tasks/README.md` are already modified in the working tree, edited by the architect; the README 012 status line may still read "spec ready").

## [2026-11-24] sync | task 012 committed and pushed
No raw files added or changed. Git facts (verified with `git log` / `git fetch` in this session, not in raw).
- Pushed to origin/main: `568ec8a` (Add mb_rtu FC03 RTU frame codec with host tests, task 012; `firmware/components/mb_rtu/`, host REQUIRES in `firmware/test/host/main/CMakeLists.txt`) and `32709f7` (Record task 012 acceptance; bound reply length in spec 014; wiki section 7, project-goal, index, log, RESUME, `tasks/012`, `tasks/014`, `tasks/README.md`).
- Task 013 (lint + ELF check without esp-modbus) handed to `firmware-dev` (sonnet); in progress. No 013 file changes were visible in the working tree when this entry was written.
- RESUME.md updated: last step, status (origin/main = `32709f7`), next steps, start prompt unchanged.
- Not changed: concepts/ and index.md (no content change in this step).

## [2026-11-24] sync | task 013 review decisions
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (task 013 first pass, verified output, not in raw; not committed).
- Task 013 first pass by `firmware-dev` (sonnet): R1/R3/R4/R8 rewritten for E2 (self-test 218 cases); `firmware/tools/check_elf_symbols.py` (24 self-test cases, stdlib only) as POST_BUILD hook on the ELF (`CMAKE_NM` = `xtensa-esp32s3-elf-nm`); `DMT_ELF_REQUIRED_SYMBOLS` empty until 006; esp-modbus gone from manifests, lock file and `managed_components`. `build-verifier` PASS (esp32s3 0 warnings; host 118/0/0; ELF `forbidden 0 found; required: none configured`). Five guard proofs failed the build as expected; the ELF guard proof needed `noinline` plus a side effect (an empty function was inlined away). `firmware-reviewer`: APPROVE WITH MINORS, bypass table (not copied; open).
- User decisions L1–L9 (fix now): include detection (`#include`, `#import`, `%:include`, comments between `#` and the directive); deterministic comment regex; `++`/`--` banned on function-code fields; manifests match `esp[-_]modbus`; ELF check fails on empty nm output or missing `app_main`; stricter UART bans outside `components/rs485_port/` (low-level TX paths, `uart_set_*` setup calls, `uart_flush`, `uart_intr_config`, `uart_isr_register`, `uart_enable_tx_intr`); octal/binary literal bans not adopted; documented remaining limits; consequence for 014 (names `fc`/`func`/`command`, strings like `"fc=%d"` fail R8; FC hex constants decimal or named).
- Order after the fix: spec 013 amendment (architect, running) -> 013 follow-up (`firmware-dev`) -> `build-verifier` + `firmware-reviewer` -> accept; commit on request. Then 014, 006, 011, 008.
- concepts/firmware-architecture: section 3 lint summary (013 status, ELF behaviour, stricter UART bans); section 6 new subsection "Task 013 review decisions (user, 2026-11-24)" L1–L9; section 7 update paragraph and 013 row (compound-operator minor closed by 013).
- index.md summaries for firmware-architecture and project-goal; concepts/project-goal tasks line updated (013 status).
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`.

## [2026-11-24] sync | task 013 accepted
No raw files added or changed. User decisions (session 2026-11-24, not in raw) and session facts (verified output, not in raw; not committed).
- Task 013 follow-up (L1–L9, spec 013 amended by the architect, applied by `firmware-dev` on sonnet) verified by `build-verifier` PASS: esp32s3 fresh build 0 warnings; lint self-test 343 cases (0.24 s), tree scan rc 0; ELF self-test 32 cases, fails on empty `nm` output and missing `app_main` (`--nm /bin/true` exit 1); ELF summary `forbidden 0 found; required: none configured`. `firmware-reviewer` re-review: APPROVE WITH MINORS, all earlier findings closed.
- Host-test re-run NOT done (blocked by the permission classifier). User accepted 013 without it: no C code changed in 013; `firmware-dev` reported 118 / 0 / 0.
- User accepted task 013 "as is" on 2026-11-24.
- Decided, NOT yet implemented: ban the remaining ROM/register UART TX routes everywhere (R4): `esp_rom_output_tx_one_char`, `esp_rom_uart_putc` (pattern `esp_rom_(output|uart)_\w*` for TX names), `UART[0-2]->`, `REG_WRITE` / `WRITE_PERI_REG` on `UART_FIFO\w*_REG`, `soc/uart_reg.h` include. Lint follow-up before task 014.
- Open minors accepted as is for the acceptance: (1) prefix `++a[b[1]].fc` with nested brackets not detected (document); (3) docstring claim "matching is linear" false for unterminated/repeated `/*` (correct docstring or cap gap); (4) R5 `_second_argument` quadratic on 3000 × `uart_set_mode(` (pre-existing, mention); (5) self-test 1.0 s per-case timing guard may fail on a loaded machine (consider 5 s). Caller's plan: minors 1, 3, 4, 5 go into the same lint follow-up as the ROM/register ban.
- Earlier inference "R5 touched by the follow-up" confirmed correct (ten new UART setup names only in `components/rs485_port/`).
- concepts/firmware-architecture: section 3 lint summary with rule numbers R3/R4/R5/R8 as implemented; section 6 new subsection "Task 013 acceptance" (rows A1–A4); section 7 update paragraph, table row 013 and order line.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 013 pushed; follow-up decisions Q-a..Q-c
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24). Git facts from the local `git log` (pushed status user-reported).
- Pushed: `fc5b50e` (013 lint/ELF check) and `19a3e94` (013 acceptance).
- 013 follow-up started, handed to `firmware-dev` (sonnet). Decisions: Q-a yes (also ban `esp_rom_install_*`, e.g. `esp_rom_install_uart_printf` can redirect output to a UART); Q-b yes (also ban `REG_READ` / `READ_PERI_REG` on `UART_FIFO*_REG`); Q-c no (no blanket `esp_rom_*` ban).
- Minors in the same follow-up: document nested-bracket prefix `++` as a limit; correct the "linear" docstring (no cap on the gap); document the quadratic R5 helper; self-test timing guard 1 s -> 5 s.
- Order: follow-up -> `build-verifier` + `firmware-reviewer` -> accept -> commit on request. Then 014, 006, 011, 008.
- concepts/firmware-architecture: section 6 rows A1 (status), A5–A12 (new); section 7 update paragraph and 013 row. index.md summary for firmware-architecture.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`.

## [2026-11-24] sync | 013 follow-up accepted, 014 started
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (verified output, not in raw). Git facts from the local `git log` (`9ca4517` present); pushed status user-reported.
- Pushed: `9ca4517` (Ban ROM and register UART TX routes in bus-access lint, 013 follow-up). Changed files: `firmware/tools/check_bus_access.py`, `firmware/README.md`.
- Follow-up content (rows A5–A12): R4 also bans `esp_rom_output_*`, `esp_rom_uart_*`, `esp_rom_install_*` (no blanket `esp_rom_*` ban), raw `UARTn.` / `UARTn->` access, `REG_WRITE` / `WRITE_PERI_REG` / `REG_READ` / `READ_PERI_REG` on `UART_FIFO*_REG` (bounded 200-character window, linear) and the `uart_reg.h` include, everywhere including `rs485_port`; limits documented; self-test timing guard 5 s; lint self-test 372 cases (0.3 s).
- `build-verifier` PASS: fresh esp32s3 build 0 warnings (self-tests 372 / 32); ELF `forbidden 0 found; required: none configured`; fresh host build and run 118 / 0 / 0 (closes the host-run gap of 013).
- `firmware-reviewer`: APPROVE WITH MINORS (200-character window acceptable). User accepted the follow-up as is, 2026-11-24.
- Open doc minors, not fixed (firmware-architecture section 6 row A14): (a) the FIFO rule can be bypassed with a `;` inside a comment or string in the `REG_*` argument list (add to limits); (b) R5 `_second_argument` on 5000 × `uart_set_mode(` takes more than 60 s (effectively a hang; state in limit text); (c) optional self-test case for an unterminated `/*`.
- Task 014 (`rs485_port` + `mb_link`) handed to `firmware-dev` (sonnet), in progress. Bus-touching, first TX code. Next: `build-verifier` and independent `firmware-reviewer`; escalation conditions in spec 014 are hard stops.
- concepts/firmware-architecture: section 3 R4 summary (follow-up bans) and ROM/register status; section 6 rows A1, A3, A4, A5 status and new rows A13, A14; section 7 update paragraph, rows 013 and 014, order line.
- concepts/project-goal: tasks line rewritten (done and pushed: 001, 009, 010, 012, 013 + follow-up; 014 in progress; stale "not committed" text removed). index.md summaries for project-goal and firmware-architecture.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 014 review decisions
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (verified output and `firmware-reviewer` reading of the local IDF v6.0.2 source, project evidence, not in raw; not committed).
- Task 014 (`rs485_port` + `mb_link`, implemented by `firmware-dev` on sonnet): `build-verifier` PASS (fresh esp32s3 build 0 warnings; `librs485_port.a` and `libmb_link.a` built; lint 372 and ELF 32 self-tests; ELF `forbidden 0 found; required: none configured`; fresh host 118 / 0 / 0; no dependency added). No escalation condition hit. `firmware-reviewer`: APPROVE WITH MINORS.
- Reviewer's DE and ISR facts (local IDF source, not hardware-verified): DE high only during our 8-byte transmit; RTS asserted before FIFO fill (`uart.c:1191`), released in TX_DONE ISR (`uart.c:1506`); half-duplex sets `sw_rts` = 1 (RTS low, `uart_ll.h:773-783`); mode before pins; DE low before output enable (`gpio.c:228-229`); driver delete floats DE on the 10 kΩ pull-down; no reply byte lost to ISR RX-FIFO reset (`uart.c:1505`). `CONFIG_UART_ISR_IN_IRAM=y` is load-bearing for the DE release.
- User decisions on 014 minors: M1 IRAM interrupt flag on `uart_driver_install` (removes IDF "flag updated" log); M2 `#error` if `CONFIG_UART_ISR_IN_IRAM` is off; M3 document `gap_bytes` as lower bound and `max_byte_interval_us` as approximate; M4 reject 0 ms silence check. Fix now, then re-check, accept, commit (user approved the commit after the fix). `firmware-dev` applies M1–M4 (in progress).
- User decisions on 006 (architect amended spec): mute IDF `uart` log to WARN; failed hold-receive at boot is fatal; no read before a clean silence check.
- User decisions on 008 (architect amended spec): bench/site DE checks at boot, open, per transaction, with concurrent flash/NVS activity, at silence check and at close; measure slave turnaround; no answering slave gives TIMEOUT; 10–20 ms end-of-frame wait accepted.
- concepts/firmware-architecture: section 3 (ISR-in-IRAM load-bearing, counters approximate); section 4 DE timing facts; section 6 new subsection "Task 014 review decisions (user, 2026-11-24)"; section 7 update paragraph and 014 row, order line; section 8 risks (flash/NVS stall vs DE release; counters approximate).
- concepts/project-goal: tasks line (014 implemented and verified, M1–M4 pending). index.md summaries for project-goal and firmware-architecture.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 014 accepted
No raw files added or changed. User decision (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (verified output and `firmware-reviewer` re-review, not in raw).
- Task 014 M1–M4 fixes applied by `firmware-dev` (sonnet): M1 IRAM interrupt flag on both `uart_driver_install` calls; M2 `#error` unless `CONFIG_UART_ISR_IN_IRAM`; M3 counter notes in `rs485_port.h` and `mb_link.h`; M4 silence check rejects 0 ms and NULL. `build-verifier` PASS: fresh esp32s3 build 0 warnings; `librs485_port.a` and `libmb_link.a`; lint 372 and ELF 32 self-tests; ELF `forbidden 0 found; required: none configured`; guard proof (build with `CONFIG_UART_ISR_IN_IRAM` off fails with the `rs485_port` `#error`); fresh host 118 / 0 / 0. `firmware-reviewer` re-review: APPROVE.
- User accepted task 014 on 2026-11-24. Firmware committed and pushed as `987fbd1` ("Add rs485_port and mb_link FC03 read path over own RTU codec (task 014)").
- Open questions for the user, recorded (not answered), to be settled before task 008 is finalised: Q-HW1 (is an oscilloscope or logic analyser available on the bench or on site; needed for 008 B.6 and D.8b, otherwise "not measured") and Q-HW2 (the phase-1 image cannot generate flash/NVS load, so 008 B.6 "DE with concurrent flash/NVS activity" is "not done in phase 1, repeat at phase-2 bring-up", unless a test console command is added to 006).
- concepts/firmware-architecture: section 6 status line of "Task 014 review decisions" updated; new subsection "Task 014 acceptance" (K1–K5); section 7 014 row, update paragraph and order line; section 8 new open questions Q-HW1 and Q-HW2; header unchanged.
- concepts/project-goal: tasks line (014 done, next 006, 011, 008). index.md summaries for project-goal and firmware-architecture updated.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 014 docs pushed (4752afd), 006 started
No raw files added or changed. Session facts (local `git log` and `git status -sb`: `4752afd` on `main`, in sync with `origin/main`; firmware-dev handoff reported by the caller, not in raw). User decision (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) for the 006 handoff.
- Commit `4752afd` ("Record task 014 acceptance and review items in specs and wiki") follows firmware `987fbd1`. It holds the wiki log entries and the `tasks/` spec updates for 006, 008, 013, 014 and `tasks/README.md`.
- Task 006 (bus_task, probe console, `app_main`; first flashable probe image) handed to `firmware-dev` (sonnet), in progress. Not verified, not committed. Next: `build-verifier`, then `firmware-reviewer`, then user acceptance. The image has no flash/NVS test command, so Q-HW2 stays open.
- Open questions unchanged and still for the user: Q-HW1 (oscilloscope or logic analyser), Q-HW2 (flash/NVS load command in the phase-1 image). The 013 doc minors (firmware-architecture section 6 row A14) stay open.
- Not changed in this step: `firmware/`, `tasks/`, `raw/`, `.claude/`, `index.md` (no wiki page changed). RESUME.md updated. Not committed.

## [2026-11-24] sync | task 006 review decisions
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (verified output of `build-verifier` and the `firmware-reviewer` review, not in raw). Not committed.
- Task 006 (`bus_task`, `mb` probe console, `app_main`; first flashable probe image) implemented by `firmware-dev` (sonnet). `build-verifier` PASS: fresh esp32s3 build 0 warnings; lint 372 and ELF 32 self-tests; ELF `forbidden 0 found; required: mb_link_read, mb_rtu_build_fc03 present`; image 236 KB, 77% of the app partition free; no Wi-Fi, lwip, netif, BT or Matter code linked (`nvs_flash` and `esp_phy` members are force-included by the IDF startup, not used by project code); host 118 / 0 / 0; no dependency added. `firmware-reviewer`: APPROVE WITH MINORS (boot order, single-owner rule, non-blocking output, console-off-bus-UART guard and timing loop verified).
- User decision: fix all minors before commit. T1 boot hint from real state (never "silence ok" while latched); T2 status snapshot at boot and when `mb silence` stops polling; T3 `mb silence` cancels a pending manual read (small `poll_sched` API addition, spec 010 amended); T4 console-UART runtime check before `bus_task` starts; T5 "faults since boot" wording and one `# mb_link: port fault ...` comment line after a fault; T6 `log_out` priority comment.
- T7: the reviewer's 7 on-site checks are added to spec 008 (stack high-water after boot and after `mb silence 1`; abort path by absence of T lines; wait out `mb silence`; pending read cancelled; no "queue free spaces" line; latch lines; console port).
- The architect amends specs 006, 008 and 010 (running). `tasks/` not changed by the wiki-keeper.
- concepts/firmware-architecture: section 6 new subsection "Task 006 review decisions (user, 2026-11-24)"; section 7 006 update paragraph, 006 row and order line; section 8 new risk (`bus_task` 4 KB stack to verify on site).
- concepts/project-goal: tasks line (006 implemented and verified, minors to fix before commit). index.md summaries for project-goal and firmware-architecture updated.
- Open, unchanged: Q-HW1 (oscilloscope or logic analyser), Q-HW2 (no flash/NVS load command in the 006 image); firmware-architecture section 6 row A14 (013 doc minors).
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 006 accepted
No raw files added or changed. User decision (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (verified output of `build-verifier` and the `firmware-reviewer` re-review, not in raw). The session labels the fixes M1–M6; the wiki uses T1–T6 for the same items (M1 = T1 … M6 = T6).
- Task 006 review fixes applied (T1–T7, section 6 "Task 006 acceptance" V1): boot hint from the real state; status snapshot at boot and around `mb silence` (`silence_running` flag, confirmed by the user; `# silence check: started <s> s` line; `mb status` shows `boot silence: <ms> ms, activity running`); `poll_sched_cancel_manual` called by `mb silence`; console-UART runtime check after the hold, before `bus_task` starts (on failure nothing starts and the hold stays); `faults since boot` and one `# mb_link: port fault, link closed ...` line on transition; `log_out` priority comment; spec 008 carries the reviewer's 7 on-site checks.
- `build-verifier` PASS: fresh esp32s3 build 0 warnings; lint 372 and ELF 32 self-tests; ELF `forbidden 0 found; required: mb_link_read, mb_rtu_build_fc03 present`; guard proof (a missing required symbol fails the build); image 236819 bytes, about 77 % of the app partition free; no Wi-Fi, lwip, netif, BT or Matter linked; host 119 Tests, 0 Failures (new cancel-manual test passes).
- `firmware-reviewer` re-review: APPROVE (minor on shared status text: spec aligned to the code).
- User accepted task 006 on 2026-11-24. Firmware committed and pushed as `b8ad00d` ("Add bus_task, mb probe console and app_main (task 006)"). This is the first flashable phase-1 probe image; not run on hardware yet.
- concepts/firmware-architecture: section 6 "Task 006 review decisions" status line and new subsection "Task 006 acceptance" (V1–V5); section 7 006 update paragraph, 006 row and order line; section 8 new "open after acceptance" bullet, 4 KB stack risk kept as to-verify.
- concepts/project-goal: tasks line (006 done, next 011, 008). index.md summaries for project-goal and firmware-architecture updated.
- Open, unchanged: Q-HW1 (oscilloscope or logic analyser), Q-HW2 (no flash/NVS load command in the 006 image); `bus_task` 4 KB stack to verify on site; firmware-architecture section 6 row A14 (013 doc minors).
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed by the wiki-keeper (the firmware commit `b8ad00d` is the user's).

## [2026-11-24] sync | session suspended
No raw files added or changed. Session facts (local `git log` / `git status`, not in raw). Task 006 spec and wiki docs committed and pushed as `564fcc5` (on `main`, in sync with `origin/main`). User suspended the session at this point. Working tree clean except untracked `.vscode/` and `ProjectDefinitionPrompt.txt` (intentionally not committed).
- Next session starts with RESUME "Next" item 1: task 011 (fake-slave host tests and end-to-end host tests).
- RESUME.md: last step, status (tooling note on RTK-rewritten read-only Bash calls being blocked for subagents), start prompt unchanged.
- Not changed: `index.md`, concepts/, entities/, sources/, `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | Q-HW1 / Q-HW2 answered; task 011 in progress
No raw files added or changed. User decision (session 2026-11-24, not in raw) and session facts (not in raw).
- Q-HW1 answered: no oscilloscope and no logic analyser, on the bench or on site. 008 B.6 (DE timing) and D.8b (slave turnaround) are logged "not measured"; only console counters and timestamps are evidence.
- Q-HW2 decided: defer. 008 B.6 "DE with concurrent flash/NVS activity" is not done in phase 1, repeat at phase-2 bring-up. No test console command added to the 006 image.
- New residual risk: DE timing, incl. the load-bearing ISR-in-IRAM assumption, stays unmeasured in phase 1; re-check at phase-2 bring-up where possible (method without a scope still open).
- Session facts: task 011 (fake-slave host tests) handed to `firmware-dev` (sonnet), in progress, not verified. The `architect` is finalising spec 008 with these answers (in parallel; `tasks/` not touched by the wiki-keeper).
- concepts/firmware-architecture: section 8 Q-HW1/Q-HW2 moved from open to answered/decided (question text kept, answer + date added), new residual-risk bullet, "open after 006 acceptance" bullet updated; section 6 K5 row, 006 Q-HW2 note and V5 row annotated; section 7 new update paragraph (answers, 011 in progress, 008 being finalised).
- concepts/project-goal: tasks line "Next" no longer lists Q-HW1/Q-HW2 as blocking. index.md summaries for project-goal and firmware-architecture updated.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | spec 008 finalised (F1–F4); task 011 implemented
No raw files added or changed. User decisions (session 2026-11-24, not in raw; cited as user decision, session 2026-11-24) and session facts (not in raw). Not committed.
- Spec 008 finalised by the `architect` (session fact): Q-HW1/Q-HW2 applied (B.6 six DE timing items and D.8b turnaround "not measured (no instrument, Q-HW1)"; flash/NVS DE run "not done in phase 1, repeat at phase-2 bring-up (Q-HW2)"); indirect evidence (multimeter static DE level, multimeter averaged DE level during `mb probe`, complete OK replies + counters) recorded but not counted as pass; stale console texts aligned to `b8ad00d`. Awaiting user approval of the spec.
- User decisions F1–F4: F1 heap/leak check after UART delete/re-install (008 B.5) "not checked (no heap output in the 006 image)" in phase 1, no 006 change; F2 exit item 6 answered by `dur_ms` plus derived upper bound (about `dur_ms` - 25 ms, "derived, not measured"), pure turnaround "unknown, no instrument", replaces 008-b (row annotated, not deleted); F3 new hard stop 008 B.6.b (averaged DE near 3.3 V during `mb probe` on the bench -> record and stop, back to the architect; in `tasks/README.md` Escalations); F4 phase-2 DE re-check method decided later (section 8 open question).
- Task 011 implemented by `firmware-dev` (sonnet), not yet verified: `fake_slave.{h,c}`, `test_e2e_poll.c`, fixtures `README.md`, `healthy-synthetic.log`, `starred-timeout-synthetic.log`; implementer reports host 137 / 0 / 0 (was 119), 0.04 s, 10 scenarios fail under mutation, no contradiction with spec 010, no component code changed (orchestrator `git status`). Deviation `fake_tag_last()` (`ps_link_fn` carries no request kind), pending review. `build-verifier` and `firmware-reviewer` running.
- concepts/firmware-architecture: section 1 exit item 6 note (F2); section 6 rows 008-a and 008-b annotated, new subsection "Spec 008 finalisation (user, 2026-11-24)" (F1–F4); section 7 stale "needs Q-HW1/Q-HW2" texts annotated, new update paragraph, rows 008 and 011, order line; section 8 residual-risk bullet extended, new open question (F4), new hard stop (F3), open note on the 25 ms basis, "open after 006 acceptance" bullet updated.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture updated.
- Open: phase-2 DE re-check method (F4); basis of the "about 25 ms" in F2 not in the session facts; 011 verification results; 008 spec approval.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 011 verified and reviewed; user decision on the major
No raw files added or changed. Session facts (verified output, not in raw) and user decision (session 2026-11-24, not in raw). Not committed.
- `build-verifier` on 011: PASS (host 137 / 0 / 0, 0 warnings, 2.2 s; esp32s3 0 warnings; lint rc 0, self-test 372; ELF required `mb_link_read`, `mb_rtu_build_fc03` present, forbidden 0; 0 fake/e2e symbols in the target ELF; no component/main code changed; IDF-only dependencies; clang-tidy skipped).
- `firmware-reviewer` on 011: REQUEST CHANGES. Major: D16 gap rule asserted only in scenarios 1 and 6; five `poll_sched` gap mutations uncaught by the e2e tests (test-coverage gap, not a code fault). All 8 implementer deviations accepted. Minors m2–m6; informational: sweep-while-OFFLINE caught only by unit tests.
- User decision: fix the major only (gap enforced in the fake on every request + asserted at the end of every scenario, proven with the uncaught mutations); m2–m6 stay open. Fix running with `firmware-dev` (sonnet); then re-check and user acceptance.
- concepts/firmware-architecture: section 6 new subsection "Task 011 review decisions (user, 2026-11-24)"; section 7 new update paragraph, row 011 and order line annotated; section 8 new note (m5) for turning the 008 probe log into a fixture.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture updated.
- Open: the two of the 8 accepted deviations not named in the session facts.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 011 accepted (`17825cb`); spec 008 approved
No raw files added or changed. Session facts (verified output, not in raw) and user decisions (session 2026-11-24, not in raw). Not committed.
- 011 gap major fixed by `firmware-dev` (sonnet): `fake_link` fails a request starting < `FAKE_DEFAULT_GAP_MS` (100 ms) after the previous request end (D16 end-to-start, first request exempt, no setter); `assert_gaps_respected` at the end of every scenario; new e2e cases 11a (MANUAL right after a request) and 11b (MANUAL right after the OFFLINE-entering failure). Implementer mutation proof (a)–(f) all caught.
- `build-verifier` re-check PASS (host 139 / 0 / 0, 0 warnings, 2.1 s; components/ and main/ unchanged; lint rc 0, self-test 372; target build skipped). `firmware-reviewer` re-review APPROVE (re-ran (b), (d), (e): caught); new minor m7 (11b wait-for-OFFLINE loop has no iteration cap; test-suite only, no section 8 entry).
- User decisions: task 011 accepted as is; m2–m7 stay open; spec 011 not amended (11a/11b and the in-fake gap rule recorded as extra scope beyond spec 011). Code committed as `17825cb`; push after the docs commit. Spec 008 approved; `firmware-dev` writing `docs/phase1-probe/checklist.md` and `measurement-log-template.md` (in progress), then `firmware-reviewer`.
- concepts/firmware-architecture: section 6 deviation list completed (8 of 8; closes the earlier open "two deviations not named"), new subsections "Task 011 acceptance" (G1–G6) and "Spec 008 approval", major row and 008 status line annotated; section 7 new update paragraph, rows 008 and 011, order line; section 8 "open after 006 acceptance" bullet updated.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture updated.
- Open: phase-2 DE re-check method (F4); basis of the "about 25 ms" (F2); 011 minors m2–m7; 013 row A14 doc minors.
- Not changed: `tasks/`, `firmware/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 008 docs reviewed; end-of-frame wait corrected; user decisions J1–J8
No raw files added or changed. Session facts (verified output, not in raw) and user decisions (session 2026-11-24, not in raw). Not committed.
- `firmware-dev` (sonnet) wrote `docs/phase1-probe/checklist.md` and `measurement-log-template.md` (uncommitted; console strings cited to 006 file:line). `firmware-reviewer`: APPROVE WITH MINORS (major: no step tagged as transmitting); all deviations accepted.
- Architect findings (orchestrator checked in code): `mb probe` suspended while OFFLINE (`poll_sched.c` rule 8) -> false-pass risk for B.6.b; `mb poll off`/`mb silence`/`mb addr` cancel a sweep; `link counters: n/a` returns early (no `faults since boot`).
- Conflict recorded (code vs spec 014 rule 4 / spec 008 / wiki): end-of-frame wait is about 20–30 ms (`rs485_port.c:413`), not 10–20 ms. User: code stays, texts corrected. Wiki amended with struck-through history.
- Turnaround bound derivation recorded (inferred): closes the "~25 ms basis" question; bound tightened to about `dur_ms` - 34 ms; sanity check OK qty-1 `dur_ms` >= about 36 ms.
- User decisions J1–J8 (safety items only: transmit tags, B.6.b, B.5, D.2, C.4; D.3 rule; new stop on `link counters: n/a`; timing figures). Remaining docs minors open.
- concepts/firmware-architecture: section 1 exit item 6 note; section 3 "Timing" amended; section 6 rows "Rejected extras", 008-b, 008-d, F2 and F2 status note amended, new subsection "Task 008 docs review decisions (user, 2026-11-24)" (H1–H5, conflict, derivation, J1–J8, open minors); section 7 new update paragraph, row 008, order line; section 8 "~25 ms" note closed, new hard-stop/rules, false-pass risk and open-minors bullets, frame-end risk amended, after-006 bullet updated.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture updated.
- In progress: architect amends spec 008 and spec 014 rule 4; then docs update, re-review, user acceptance.
- Open: wording "unplug USB at once" in J2 recorded as given (exact trigger not stated); "first H line" taken verbatim.
- Not changed: `tasks/`, `firmware/`, `docs/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | task 008 accepted (docs `4be04e3`); phase-1 tasks complete
No raw files added or changed. Session facts (verified output, not in raw) and user decisions (session 2026-11-24, not in raw). Not committed by the wiki-keeper.
- `architect` amended spec 008 and spec 014 rule 4; the two leftover "10–20 ms" statements corrected (014 rule 4 earlier sentence -> "20 ms (2 ticks), measured from the last byte, up to one tick longer"; `tasks/README.md` line 34 -> "about 20–30 ms"); only "was 10–20 ms" history notes remain in `tasks/`.
- `firmware-dev` updated `docs/phase1-probe/checklist.md` and `measurement-log-template.md` (S1–S9 applied; extra `[TRANSMITS]` tags: B.4.2, B.5.1 and B.11.1 "only if the 5 s window is missed", B.7, B.10, B.14.4, D.7).
- `firmware-reviewer` re-review: APPROVE WITH MINORS (S1–S9 verified against the code, tags correct, nothing unsafe). User: two minors fixed (B.4.3 tag; D.9 tag note names only `mb poll on`); orchestrator verified.
- User accepted task 008; docs committed as `4be04e3`. All phase-1 tasks done; probe image built, not flashed.
- Closed: J2 "unplug USB at once" applies only to the B.6.b hard stop; J7 "first H line" = first `H <t> <health>` console line after boot.
- concepts/firmware-architecture: section 6 rows J2/J7 clarified, conflict paragraph and status line annotated, new subsection "Task 008 acceptance" (P1–P6); section 7 new update paragraph, row 008, order line; section 8 B.6.b hard stop, J7 rule, open-minors bullet and after-006 bullet updated.
- concepts/project-goal: tasks line. index.md summaries for project-goal and firmware-architecture updated.
- Open (unchanged): 008 docs minors; phase-2 DE re-check method; 011 minors m2–m7; 013 row A14. New: S1–S9 items not listed individually in the session facts.
- Not changed: `tasks/`, `firmware/`, `docs/`, `raw/`, `.claude/`.

## [2026-11-24] sync | task 008 specs + wiki committed as `13b0591` and pushed (`17825cb`, `537200e`, `4be04e3`, `13b0591`); `main` in sync with `origin/main`, no page changes

## [2026-11-24] sync | working-mode decisions S1–S5, phase-2a gate change, wiki slimmed (S2)
No raw files added or changed. User decisions (session 2026-11-24, not in raw).
- S1 wiki updated once per task at acceptance (progress in `RESUME.md` and git); S2 slim the wiki; S3 full `firmware-reviewer` only for bus-touching code, else `build-verifier` + one review at feature end, no re-review loop for text-only fixes; S4 fewer, bigger tasks, short specs, `firmware-dev` sonnet (haiku for small edits); S5 open questions batched once per task, recommended defaults for minor items.
- Gate change: phase 2a (bus-independent Matter skeleton on a fake/simulated register model; no new bus code, no writes) may start now; phase 2b (real Modbus <-> Matter mapping, anything touching the bus) still waits for the probe log in `raw/` + `/capture`. Supersedes "stage 2/3 specs only after the probe log" for the bus-independent part only. Architect drafting the phase-2a plan.
- New page concepts/firmware-history (progress diary, moved verbatim with citations: header addenda, section 1 item 6 notes, superseded D7 and lint texts, task 002/013/014/006/008/011 subsections in full, section 7 narrative and old table, section 8 full text incl. closed items, superseded v0.2, pre-slimming wording of the compacted sections).
- concepts/firmware-architecture slimmed 678 -> 431 lines: section 1 phase 2a/2b; section 6 new "Working mode and gate" table, decisions as compact rows; section 7 compact task status table; section 8 one line per item, closed items moved.
- concepts/project-goal: gate change and working-mode bullet; pointers to firmware-history. index.md: one-line summaries for project-goal and firmware-architecture, new firmware-history entry.
- Not changed: `tasks/`, `firmware/`, `docs/`, `raw/`, `.claude/`. Not committed.

## [2026-11-24] sync | phase-2a plan approved; Matter controllers; ELF-check scope correction
No raw files added or changed. User decisions and user statements (session 2026-11-24, not in raw); controller notes marked external, unverified.
- Phase-2a plan (2a-1..2a-9): separate `firmware/matter/` project (esp_matter ^1.6.1, own sdkconfig/partitions, 16 MB inferred), reuses `daikin_regs` + `reg_model`, no bus code, DE not driven; EP1 read-only from `sim_source`, writes rejected, Fan in 2b; separate Matter bus-symbol check; tasks 2a-A (step 0 registry-only build stop) and 2a-B (ids pending); Q-HW2 moved to 2b.
- Controllers: chip-tool + Home Assistant (Core, separate `python-matter-server`) + Apple Home for 2a; SmartThings on site later. User setup: HA Core in Docker on Synology, Apple TV, site has SmartThings hub.
- Correction: `check_elf_symbols.py:22` forbids only `mbc_|mbm_|mbs_|mb_link_write`; "no Wi-Fi/lwip/Matter linked" was a manual `build-verifier` item, not tooling (orchestrator, local inspection). No earlier wiki text claimed tooling enforcement; clarification added.
- concepts/firmware-architecture: section 1 phase 2a, section 3 ELF bullet, section 5 intro, section 6 gate row + new "Phase-2a plan" table, section 7 rows 2a-A/2a-B, section 8 risks (Q-HW2 -> 2b, RAM, image size, step 0).
- concepts/dev-environment: ELF note, new "Matter controllers" table, open questions 2 and 4. concepts/project-goal: one line. index.md summaries.
- Not changed: `firmware/`, `tasks/`, `docs/`, `raw/`, `.claude/`. Not committed.

## [2026-11-25] sync | task 015 (Matter skeleton) build-verified; decision 2a-10 NONVOLATILE attributes
No raw files added or changed. Session facts (orchestrator + independent `build-verifier`, local inspection) and user decision (session 2026-11-25, not in raw). Task 015 not yet reviewed or committed; wiki kept small (S1).
- Decision 2a-10 "Accept + limit": esp_matter 1.6.1 creates both occupied setpoints, SystemMode and ControlSequenceOfOperation as NONVOLATILE (public API cannot clear it); keep the default, 016 updates only on change with `attribute::set_deferred_persistence`, architect adds a flash-wear estimate to spec 016; consequence: NVS write per change, stored value overrides initial value at boot until first update.
- concepts/firmware-architecture: section 3 "NVS wear" note; section 6 row 2a-10; section 7 rows 015/016 + "Task 015 verified facts" (step 0 passed, lock contents, build, image size/partitions, warnings, bus guard, C++ deviation, GPIO0 reset); section 8 three 2a risks closed, new open item (D1–D7, N16R8 flash/PSRAM inferred, host tests blocked by `libbsd-dev`).
- concepts/dev-environment: open question 2 step-0 result. index.md: firmware-architecture summary.
- Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | NVS wear conflict fixed; 2a-10 60 s deferral approved; 015/016 commits
No raw files added or changed. Sources: esp_matter 1.6.1 source (`esp_matter_data_model.cpp`, read by the `architect` 2026-11-25; external, not in raw), user decision (session 2026-11-25), git history (local inspection).
- concepts/firmware-architecture section 3 "NVS wear": old "no NONVOLATILE flag" sentence marked superseded; current: OccupiedHeating/CoolingSetpoint + SystemMode NONVOLATILE; bridge pushes only changes (esp_matter also skips unchanged writes); deferred persistence on the 3 attributes, global `CONFIG_ESP_MATTER_DEFERRED_ATTR_PERSISTENCE_TIME_MS=60000` (rate limit, not quiet-period); boot behaviour (`first=true`, under 1 s, inferred); wear estimate 4,320 writes/day ~38 years (3 s: ~1.9 years), assumption half of 48 KB NVS free (unverified, `nvs_get_stats`).
- Conflict recorded, not resolved: task-015 finding listed ControlSequenceOfOperation as NONVOLATILE too; architect note names only 3 attributes. Open item added in section 8.
- Section 6 row 2a-10: 3 attributes, 60 s Kconfig, user approval of 60 s 2026-11-25. Section 7: 015 committed `9dbace6` (specs `bb2b004`), still not reviewed (review after 016); 016 being implemented by `firmware-dev`.
- index.md unchanged (summaries still valid). Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | phase-2a result: task 016 reviewed + verified; CSO NONVOLATILE resolved; libbsd-dev installed
No raw files added or changed. Session facts (orchestrator + independent agents, local inspection; esp_matter 1.6.1 source lines external, not in raw) and user decision (session 2026-11-25).
- concepts/firmware-architecture section 7: rows 015/016 (feature-end review 015+016: 0 blocker, 2 major, 8 minor, fixed, delta-reviewed, re-verified; 016 not committed); new "Task 016 verified facts" (host 62/0/0, image 0x1b3260 = 42.5 %, check_no_bus, phase-1 regression 372 lint + 139/0/0, review fixes, accepted deviations, notes for 2b); accepted 015 deviations.
- Section 3 "NVS wear": conflict resolved: ControlSequenceOfOperation is NONVOLATILE (`esp_matter_attribute.cpp:2131-2132`, `thermostat.cpp:368`), never updated (stays 4), writes rejected, no wear, no spec change.
- Section 8: on-device item now 015 D1–D7 + 016 O1–O9 + NVS free space; new provisional items (a) standby exit with stale 233, (b) 247 bit 5 with stale 245/246; STAT both/neither bits provisional "unusable"; CSO and libbsd-dev items closed.
- concepts/dev-environment: `libbsd-dev` installed, `~/esp-host-stubs` CPATH workaround no longer needed; open question 3 closed. index.md: firmware-architecture summary.
- Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | task 016 commit ids
No raw files added or changed. Session facts (local git, not in raw): task 016 code committed and pushed as `03dacf5`, wiki/RESUME record as `2f932e7`. concepts/firmware-architecture section 7: 016 row and phase-2a line now carry the commit id; index.md summary updated. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | phase-2a first on-device run; softAP finding; controller/flash setup
No raw files added or changed. Sources: bench observation 2026-11-25 (user-run, board logs read by the orchestrator; not in raw), user setup statements.
- concepts/firmware-architecture section 7: rows 015/016 on-device status; new "Phase-2a on-device run" (hardware confirmed; D1–D5, O1–O6, O8, O9 pass; O9 idle 64 s only; D4 IM status code unverified; D6, D7 Apple Home, O7 pending; softAP finding). Section 8: softAP finding open (spec 017 awaiting approval), on-device remainder list, N16R8 item closed.
- concepts/dev-environment: "Flashing from WSL2" (usbipd-win, CH343 `/dev/ttyACM0`, erase-flash); controllers table: python-matter-server Container Manager setup, Android commissioning path, ASUS RT-AC88U IPv6 / roaming assistant / AP isolation fix; open questions 1 and 4 closed.
- entities/esp32-s3-wroom-1: confirmed chip/flash/PSRAM/console facts from the boot log.
- index.md: summaries of dev-environment, firmware-architecture, esp32-s3-wroom-1. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | task 017 done: station-only Wi-Fi, softAP closed
No raw files added or changed. Sources: session facts (build-verifier, review, local git; not in raw), bench observation 2026-11-25 (user + orchestrator), CHIP/IDF source lines *(external)*.
- concepts/firmware-architecture section 7: row 017 (done, `6b10c93`, spec + wiki `225bf37`, 2 optional log-text minors); phase-2a line; "Task 017 on device" (warning on first boot, `mode : sta`, network gone, HA reconnected; root cause H2, `ESP32Utils.cpp:116-120`); conflict recorded: `esp_wifi.h:382` "default mode is station" vs observed STA+AP after init.
- Section 8: softAP item closed; on-device list now D6 + 017 D5, D7 Apple Home, O7/D4 status code, O9 idle 2 min, O3 timing, reset-task stack, NVS free space.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | BOM document outside the wiki
No raw files added or changed; no wiki pages changed. User request: wrote `docs/BOM.md` (checklist BOM for bench, on-site phase-1 probe, Matter controllers, final deployment) from entities/ekwhctrl1, entities/max485, entities/esp32-s3-wroom-1, concepts/bus-topology, concepts/firmware-architecture sections 4/7/8, concepts/dev-environment and `docs/phase1-probe/checklist.md`. Items not decided in the wiki (node power for deployment, isolation, enclosure, bus cable, mounting, bias) listed as open questions. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-25] sync | session end, RESUME next-step order
No raw files or wiki pages changed. RESUME.md "Next" reordered per user (phase-1 bench B first, then on-site/probe log, later on-device items, open deployment decisions). Not changed: `raw/`, `firmware/`, `tasks/`.

## [2026-11-27] sync | MAX485-M B.2 measurements; module bench-only, MAX3485 replacement (D23)
No raw files added or changed. Sources: user bench measurements (multimeter, bare unpowered MAX485-M, same both lead polarities) and user decisions, session 2026-11-27 (not in raw); `datasheet-reader` re-read of raw photo `20261107_192127.jpg` (2026-11-27, image read visually); architect assessment, session 2026-11-27 (design conclusions, tagged *inferred*).
- entities/max485: status line (bench-only, MAX3485 replacement); resistor designators R1..R4 = RO/RE/DE/DI (codes tentatively "103"), R5/R6 "203" (low), R7 "121", R8 likely LED series resistor (revises "possibly bias"), U1 still illegible; B.2 table (logic pins 10 k to VCC / 40 k to GND, VCC-GND 30 k, A-VCC 20 k, B-GND 10 k, A-B 120 Ω); consequences (DE ~3.3 V while GPIO6 floats -> violates D8 on a live bus; DI injection minor; RO divider rejected; pre-init DE not covered by bench); open items (buying criteria, fail-safe idle with 120 Ω).
- **Conflict resolved by measurement:** 2026-11-07 user statement "no on-board termination" vs photo R7 "121": A-B = 120 Ω measured -> R7 is a fitted 120 Ω termination. History kept on entities/max485, sources/max485-module-photo and concepts/bus-topology.
- sources/max485-module-photo: re-read results, conflict section (resolved 2026-11-27), open items.
- concepts/firmware-architecture: section 4 divider rejected, bench wiring (5 V VCC, GPIO 5/4/6, 10 k DE pull-down, BZX55C5V1 forward + 20 k pull-up, static check, PC USB power), module replacement, termination/bias note; section 6 new row D23 (heading D1–D23); section 8 termination/bias item updated, new open items (replacement module + buying criteria, RX static check, pre-init DE not covered, DI injection minor).
- concepts/bus-topology: follow-up termination line and items 3/3a updated.
- index.md: summaries of max485-module-photo, firmware-architecture, max485. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-27] sync | phase-1 bench run (checklist B) complete; R2, console race, bench 3.3 V, MAX3485 criteria
No raw files added or changed. Sources: user bench run and readings (multimeter), session 2026-11-27; console capture `docs/phase1-probe/bench-2026-11-27.log` (project file, untracked, not in raw; spot-checked by the wiki agent: no `queue free spaces` / BADFRAME lines, stack 2768 / 3008 B, header line); architect assessments and user decisions, session 2026-11-27 (not in raw). Wiki kept to verified facts and decisions (S1).
- concepts/firmware-architecture: section 4 bench wiring (VCC from the board 3.3 V pin, original D23 = 5 V kept as history; revised static RX check PASS; DE ≈ 2.2 V with pull-ups at 3.3 V, inferred); section 6 D23 amendment + new table "Phase-1 bench decisions" (R2, console-race fix with 2b, bench VCC); section 7 phase line + new "Phase-1 bench run 2026-11-27" (setup, B.1–B.15 results, R7 caveat, console-init race defect); section 8 probe-not-run item closed, stack result, RX-check item closed, silence-check risk observed, new items (console race, bench power, re-run leftovers), MAX3485 buying criteria + arrival tests + wiring, pending BOM/checklist edits.
- entities/max485: bench supply 3.3 V (out of rating if U1 is a 5 V part, inferred), consequences at 3.3 V, fail-safe idle with R7 insufficient (A–B 0.01 V), open items point to the criteria. concepts/bus-topology item 3a. entities/esp32-s3-wroom-1: bench pins, 5 V pin issue. concepts/project-goal: bench-run note.
- Observation recorded as open (not resolved): the capture holds a second LATCHED boot (lines ~96–163) not covered by the session notes (which name only the first boot); possibly the static-RX-check boot (inferred).
- index.md: summaries of project-goal, firmware-architecture, max485, esp32-s3-wroom-1. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-27] sync | on-site prep decisions (MAX485-M on site, D8 risk accepted, relaxed latch, RO direct); phase-2b plan approved; bench open questions resolved
No raw files added or changed. Sources: user decisions, session 2026-11-27 (architect assessment 2026-11-27 as basis; not in raw); orchestrator reading of `docs/phase1-probe/bench-2026-11-27.log` (project file, untracked, not in raw; capture lines 92/158/226 and the `I (289) main_task: Calling app_main()` line spot-checked by the wiki agent, local inspection); `firmware/main/main.c:93` (local inspection, read only).
- Resolved the two open questions of the previous entry: second LATCHED boot (capture line 158, after `mb log on`) = D23 static RX check boot (GPIO4 held low, latch expected); following boot (line 226, `# silence ok`) = ESP-side isolation boot, activity 0.
- concepts/firmware-architecture: section 4 new "On-site phase-1 wiring" bullet (MAX485-M, VCC 3V3, R7, single 10 kΩ DE pull-down, RO direct + 20 kΩ pull-up, never 5 V, B.16 re-check) and on-site termination rule; section 6 D8 note (unchanged, risk accepted, 1 kΩ mitigation rejected), D13 note, D23 amendment (on site with MAX485-M overrides "bench only"; MAX3485 = deployment), R2 superseded for the site run, console-race row refined, Gate row amended for 2b-A, new tables "On-site phase-1 decisions" OS1–OS4 and "Phase-2b plan" 2b-P1..P10 + tasks + gate; section 7 rows 2b-A/2b-B/2b-C, next-step line, bench-run bullet (questions resolved); section 8 F4 decided (2b-P8), user-accepted DE boot-window risk, relaxed latch, termination/error-rate rule, D23 item, new open item (2a Matter image never drives GPIO6, *inferred*).
- entities/max485, concepts/bus-topology items 3/3a, sources/max485-module-photo, concepts/project-goal: amendment notes (MAX485-M on site, MAX3485 deployment). index.md: summaries of project-goal, firmware-architecture, max485.
- Supersession recorded, not a source conflict: D23 "bench only" and R2 "repeat B.1–B.7 on the MAX3485 before site" superseded by the user's OS1/OS4; checklist A.5 "DE held low by the pull-down" corrected (module pull-ups).
- Outside the wiki (user request): `docs/phase1-probe/checklist.md` (header, A.5, A.6, B.1.1, B.2, new B.16, C.3, D.1, D.2 relaxed latch, new D.2a, D.4, D.8, exit item 11, console-race note) and `docs/BOM.md` (sections 1, 2, 4). Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-27] sync | MAX485-M hard rule OS5, B.16 latch default, spec 018 status, 1000 Hz tick item
- concepts/firmware-architecture: section 6 on-site table new rows OS5 (user hard rule: never run an image without the early DE hold, i.e. the 2a Matter image, with A/B wired; disconnect A/B before re-flashing Matter after the site run) and "B.16 latch" (orchestrator S5 default: latch -> reboot, at most 2 repeats; BADFRAME / gap_bytes > 0 -> stop); section 7 row 2b-A -> 018 (2b-A), spec written, awaiting user approval; section 8 open item "2a image never drives GPIO6" closed by OS5; new open 2b-B item (architect assumption A4 = spec 018 S7: 1000 Hz tick, end-of-frame window ~5–6 ms vs ~20–30 ms, still >= t3.5 4.0 ms external; decide in 2b-B with the probe log).
- Outside the wiki (caller request): `docs/phase1-probe/checklist.md` A.6 (hard rule), B.16 (latch retry), D.11 (disconnect A/B before Matter re-flash); `docs/phase1-probe/measurement-log-template.md` rows `B16.activity`, `B16.results`, `B16.gap`, `D2a.ab_idle`. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-27] sync | OS6 on-site console control test; spec 018 paused
No raw files added or changed. Source: user decision, session 2026-11-27 (not in raw).
- concepts/firmware-architecture: section 1 phase-1 amendment note (control test via probe-image console commands after the read probe on the same site visit: setpoint, on/standby, fan speed, season/mode; phase-3 writes brought forward for the probe image; architect design pending, no spec) and phase-3 pointer (Matter / HA control path stays 2b + phase 3); section 3 "Writes" note (applicability pending the design); section 6 D2 amendment pointer + new row OS6 in "On-site phase-1 decisions"; section 7 row 018 (2b-A) paused, to be revised afterwards (possibly incl. writes), next-step line amended.
- Supersession by user decision, not a source conflict: "write code compiled out until phase 3" (section 1, D2, D10, stage-1 "Write code" row) amended for the probe image.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-27] sync | console-write design approved (W1–W14); task 019 spec in progress, 018 Part B dropped
No raw files added or changed. Source: user decisions W1–W14 on the architect's console-write design, session 2026-11-27 (not in raw). Register meanings cross-checked against existing wiki pages only (flag-registers, register-map, web-restriction-flags), not re-read from the PDF.
- concepts/firmware-architecture: section 1 OS6 note -> approved (separate phase-1 write variant, one image for the trip, disarmed for C/D, no flashing on site); section 3 "Writes" note (write-variant rules differ; never-written list kept) and compile-time gate amendment (FATAL removed in `firmware/main`, kept in `firmware/matter`; overlay `sdkconfig.defaults.write`, `build_write/`; lint R7/R8 and ELF two modes to come with spec 019); section 6 D2 / D10 amended, stage-1 "Write code" row superseded, OS6 row amended, new table "Console-write decisions W1–W14"; section 7 row 018 (Part B dropped, revise after the trip into a combined 2b+3 plan), new row 019 (spec being written), next-step line; section 8 new risks (write endurance / EEPROM unknown, season / plant side effects, schedule: no reviewed 019 before the trip -> read-only trip).
- Supersession by user decision, not a source conflict: "write code compiled out until phase 3" and the phase-1 FATAL on `CONFIG_DMT_BUS_WRITE` amended for the write variant; Matter-path write rules (D22, ≤ 1 retry) stay for phase 3.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-27] sync | N420384A wording fixes (reg 247 flags, 231/233/201, FC 03/06) after visual re-check; spec 019 approved
No raw files added or changed. Sources: `datasheet-reader` visual check 2026-11-27 of `EKWHCTRL0.EKWHCTRL1.EKRTCTRL1_Installation manual_N420384A_English.pdf` (pp. 3–7 image-verified) and `EKWHCTRL1,EKRTCTRL1,EKWHCTRL0_Installation manual_N420384A ModBus RTU_English.pdf` (p6 image-verified, pp. 3–4 text layer only); wiki agent cross-checked the quotes against the pdftotext layer of both files. User decisions, session 2026-11-27 (not in raw).
- concepts/web-restriction-flags: rewritten table with printed wording: FLAG 0 "Led WEB OFF" / "If = 1, the ⚠ icon is always set to off" ("WEB icon" = interpretation); FLAG 4 exact text (local keys only, Modbus effect not stated); FLAG 5 function/effect + below-table sentence; FLAG 7 = power key **and** SET+ 5 s, action "inhibition of FLAGS 1/6 for 1 hour" quoted ("1–6" = interpretation); bit numbering FLAG n = bit n inferred (medium-high); FLAG 1 "(247.0)" confirmed on image in both files; full persistence sentence, scope ambiguous; no EEPROM / endurance / write-rate statement.
- **Correction (wiki error, not a source conflict):** "SET+ e SET-" (file 2) belongs to FLAG 4's effect text, not FLAG 7; FLAG 7 previously lacked the power key. Fixed in concepts/web-restriction-flags and sources/n420384a-modbus-rtu.
- concepts/register-map: 233 range as printed "0/3 (inv)/5 (est)", 0 meaning not stated, winter/summer and 0 = seasonal auto marked inferred; 231 Note 2 quoted, out-of-range behaviour not stated; 201 legend incl. "Sutomatic", bits 3/5/6 "-", bits 8–15 reserved.
- concepts/modbus-rs485-link: exact p3 FC quote; FC16 not mentioned; no terminal named (link to "A A B B -" inferred via legend "A – ModBus RTU Serial Connection").
- sources/n420384a-english: 2026-11-27 re-check section. sources/n420384a-modbus-rtu: FLAG 4/7 correction.
- concepts/firmware-architecture: section 7 row 019 (spec approved with A1–A10, `a3ea455`, decisions `c6c2a32`, 019a in implementation, 019b review path) and next-step line; section 8 new items: no bench Modbus slave (first FC06 on site, user-accepted, host fake-slave tests as pre-trip check), 247 bit numbering to confirm on site, out-of-range 231 write behaviour unknown, persistence / endurance not stated.
- index.md: summaries of firmware-architecture, modbus-rs485-link, register-map, web-restriction-flags. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | task 019 code complete (019a 2d8ec44 A6, 019b f65f465 B1–B4), roadmap pointer, lint pass
S1 exception (user request, relayed by the orchestrator 2026-11-28): verified code status of task 019 recorded now; the bench acceptance B.W.1–B.W.8 is recorded later. No raw files added or changed (raw/ re-checked: 5 files, all mtimes ≤ their source pages' `updated`). Sources: session facts (`build-verifier`, `firmware-reviewer` reports), `tasks/019-probe-console-writes.md` (amendments A6, B1–B4, roadmap), local inspection of `firmware/tools/check_elf_symbols.py`, `firmware/tools/check_bus_access.py`, `firmware/matter/tools/check_no_bus.py`, `docs/phase1-probe/checklist.md`, `tasks/README.md`.
- concepts/firmware-architecture: s1 phase-1 line (write code compiled out in the read image only), OS6 amendment status (019 code complete, B.W pending), new "Roadmap to production" subsection (architect, not specified); s2 `write_guard` row (exists since 019); s3 new subsection "Phase-1 write image: rules added by the 019 reviews" (A6 TX suppression while STOPPED/LATCHED, address captured at PRE, lost-VERIFY split, hooks; B1 Matter guard; B2 fixes; B3 left as is; B4), gate bullet (R7/R8/R9, ELF modes, build-dir guard, B1 correction), R7/R8 bullets marked superseded, Matter check_no_bus prefixes + self-test 46; s6 D10, W3, W11, stage-1 "Write code", console-race, OS6, 2b-P4 rows amended (B1 correction, P4 done in 019b, new main.c order); W-table checklist note; s7 rows 006 (bench run), 018 (spec committed, README row exists), 019 + new 019a / 019b rows, current Next (2026-11-28), "Task 019 verified facts" (host 201/0/0, 0x39eb0 / 0x3c120, GO, a–g pass, header `fw=<git short hash at build time> writes=console`), bench-run defect note; s8 console-race item resolved in code (B.W.1 confirm), Matter write guard closed (B1), log ring drop item added, B.W.7 stack added to the stack item, schedule risk updated.
- concepts/project-goal: phasing and node-role lines amended (OS6/W1), stale "Next: flash the probe image" struck, new "Status 2026-11-28" bullet with roadmap pointer.
- concepts/bus-topology, entities/ekwhctrl1: "FC06 only on Matter commands" / "write code compiled out until phase 3" lines given OS6/W1 amendment markers.
- concepts/dev-environment: old ELF-check scope line marked superseded (modes). entities/max485: "on-site run waits for it" struck (superseded by the amendment below it).
- Lint (whole wiki): no broken links (one ellipsis wikilink placeholder in the 2026-11-07 sync entry of this log is prose, left as is, log is append-only), no orphans, every page in index.md, front matter complete, all cited raw files exist, no stale source pages. Contradictions fixed as above (superseded markers, no silent deletion).
- index.md: summaries of firmware-architecture and project-goal. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] capture | ESP32-S3-DEV-N16R8-US_EN_10048120.pdf
Module datasheet: Espressif "ESP32-S3-WROOM-1 / WROOM-1U Datasheet v1.4" (2024-11-14) behind a Hestore cover, 53 PDF pages (PDF page = printed + 1). Read visually by `datasheet-reader` 2026-11-28; wiki agent spot-checked PDF p13 as an image. Sibling `...10048120.pdf:Zone.Identifier` = Windows download marker, not a source, not ingested.
- New sources/esp32-s3-wroom-1-datasheet (N16R8 variant, pins, strapping, PSRAM GPIO35–37, boot, electrical, "not stated").
- entities/esp32-s3-wroom-1: rewritten around the datasheet; "no datasheet in raw yet" removed; operating temp −40…65 °C; GPIO / level facts; **conflict recorded:** brief "ESP32-S3-WROOM-1-N16R8-M" vs datasheet ordering code "ESP32-S3-WROOM-1-N16R8" ("-M" in neither raw document, probably the board/shop name, inferred, unresolved); boot-log DIO vs Quad SPI noted as not a conflict.
- concepts/firmware-architecture s4: GPIO avoid list now sourced and refined (26–32 flash inferred, 33/34 not module pins, 35–37 PSRAM fn b, 39–42 JTAG, 48 RGB LED, 0 BOOT, 19/20 USB2; TX 5 / RX 4 / DE 6 confirmed free); correction: 33/34 were wrongly listed as PSRAM; RO at 5 V exceeds V_IH max ≈ 3.6 V (sourced). s8: new open item GPIO4/5/6 reset pull state not stated (series datasheet not in raw).

## [2026-11-28] capture | ESP32-S3-DEV-N16R8-US_EN_10048120 (1).pdf
Board schematic "YD-ESP32-S3-COREBOARD" (VCC-GND studio, 2022/6/1, rev "*") behind a Hestore cover, 2 PDF pages. Read visually by `datasheet-reader` 2026-11-28; wiki agent spot-checked p2 as an image. Board identity = user's board *inferred* from the shared Hestore number 10048120. Sibling `...(1).pdf:Zone.Identifier` = Windows download marker, not a source.
- New sources/yd-esp32-s3-coreboard-schematic and entities/yd-esp32-s3-coreboard (connectors, power path, J1/J2 pinout, peripherals, hazards, open questions).
- **Correction (wiki hypothesis, not a source conflict):** "5 V pin only fed from the other USB connector" is wrong; J1-21 is an input behind D3, tied to the 5 V net only if the 0 Ω "IN-OUT" link is fitted (inferred explanation of the user's 2026-11-27 observation, to confirm on the board). Updated in entities/esp32-s3-wroom-1, entities/max485, concepts/firmware-architecture s4 (bench wiring) and s8 (bench power item); old wording struck, not deleted.
- index.md: two sources, one entity added; esp32-s3-wroom-1 and firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/` (`docs/BOM.md` checked: no 5 V pin claim). Not committed.

## [2026-11-28] sync | user board observations: IN-OUT bridge empty, USB-C labels COM / USB
No raw files added or changed. Source: user observation of the physical board, session 2026-11-28 (not in raw), relayed by the orchestrator; combined with [[sources/yd-esp32-s3-coreboard-schematic]] p2.
- entities/yd-esp32-s3-coreboard: "IN-OUT" bridge (front, labelled "inout") is empty -> 5 V header pin J1-21 is not fed from either USB port; "5 V pin seems not working" explained (board identity still inferred); consequence: the 5 V pin cannot power the MAX485 module without soldering (user cannot solder), module stays on 3V3. USB-C labels "COM" / "USB"; COM = USB1 CH343P, USB = USB2 native *(mapping inferred)*. Open questions: IN-OUT and labels answered; PCB board name unknown to the user (low priority, still open).
- entities/esp32-s3-wroom-1, entities/max485: 5 V notes amended with the confirmation.
- concepts/firmware-architecture s4 bench wiring: confirmation added; s8 bench-power item closed (explained by user observation + schematic). s8 GPIO4/5/6 reset pull state item unchanged (series datasheet skipped by the user for now).
- concepts/dev-environment: flashing note on the connector labels (COM = CH343 port); front matter sources += the schematic file.
- index.md: yd-esp32-s3-coreboard and esp32-s3-wroom-1 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | user board observation: PCB print "ESP32-S3-N16R8"
No raw files added or changed. Source: user observation of the physical board, session 2026-11-28 (not in raw), relayed by the orchestrator.
- entities/yd-esp32-s3-coreboard: printed board name "ESP32-S3-N16R8" recorded (not "YD-ESP32-S3-COREBOARD", no "-M"); neutral evidence, board identity stays inferred (Hestore 10048120 + empty IN-OUT bridge, COM/USB labels, CH343 console). Open question "board name printed" answered.
- entities/esp32-s3-wroom-1: "-M" section gets the data point (no "-M" on the PCB print); conflict with the project brief left open.
- index.md: yd-esp32-s3-coreboard and esp32-s3-wroom-1 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | external evidence: GPIO4/5/6 reset state high-Z
No raw files added or changed. Source: user's internet search, session 2026-11-28, no source document in raw; recorded as external, user-reported, unverified.
- concepts/firmware-architecture s8: open item "reset pull state of GPIO4/5/6" kept open; evidence added (high-Z, input buffer / output driver / internal pulls disabled during and right after reset), noted as consistent with the D8 / OS2 assumption (GPIO6 floats, DE ≈ 2.2 V until `mb_link_hold_receive`), GPIO4 held by the external 20 kΩ pull-up, GPIO5 by the module's DI pull-up *(inferred)*. Confirmation needs the ESP32-S3 series datasheet IO MUX reset-state table in raw.
- entities/esp32-s3-wroom-1 ("Not stated" item) and entities/yd-esp32-s3-coreboard (GPIO pulls line): short notes added.
- index.md unchanged (summaries still accurate). Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site wiring: external 20 kΩ GPIO4 pull-up removed
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw), relayed by the orchestrator.
- concepts/firmware-architecture: s4 "On-site phase-1 wiring" bullet and s6 OS4 row amended (old text kept): diode **and** the external 2 × 10 kΩ (20 kΩ) pull-up GPIO4 -> 3.3 V removed; RO direct to GPIO4; only external resistor = single 10 kΩ DE + /RE pull-down (GPIO6); deviation from OS4 accepted by the user. Module RO pull-up R1 (10 kΩ to VCC 3.3 V, B.2) likely makes the external one redundant *(inferred, unverified)*; check = B.16 on site with A/B open before connecting, result pending. s8 GPIO4/5/6 reset-state item: GPIO4 hold note amended.
- entities/max485: on-site wiring line amended likewise.
- index.md: max485 summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/` (checklist B.16 / OS4 text in `docs/` not edited). Not committed.

## [2026-11-28] sync | on-site B.16 PASS (RO direct, no external 20 kΩ pull-up)
No raw files added or changed. Source: user's console output on site, session 2026-11-28 (not in raw; capture being saved as `docs/phase1-probe/site-2026-11-28.log`, to go to raw after the trip).
- concepts/firmware-architecture: s4 "On-site phase-1 wiring" amendment gets the B.16 result (old "result pending" struck); s6 OS4 row likewise; s7 new "On-site B.16 2026-11-28" result line (read image `6654669-dirty`, activity 0, OFFLINE, txns 12 all timeout, bad_frame 0, `gap_bytes` 0, faults 0, stack min free 2768 B, one boot, idf_monitor checksum-mismatch warning harmless). Redundancy of the external pull-up now supported for the static / idle case, still *(inferred)* for live-bus behaviour (D.3+).
- entities/max485: on-site wiring line gets the B.16 result.
- index.md: firmware-architecture and max485 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site checklist C.1–C.4 at "A A B B -"
No raw files added or changed. Source: user measurements on site, session 2026-11-28 (not in raw; to go to raw with the filled measurement log after the trip), relayed by the orchestrator.
- concepts/firmware-architecture: s7 new "On-site C.1–C.4 2026-11-28" entry (C.1 photos; C.2 A–A / B–B continuous; C.3 A–B ≈ 135 kΩ -> no panel termination *(inferred)*, R7 only, no STOP, C3.cp skipped (A.2); C.4 node GND to "-"/A/B 0 V, panel "-"→B −2.2 V, "-"→A −0.9 V, A–B −1.26 V). s8: termination/bias item amended; new open item D.1 polarity (panel A likely inverting, *inferred*, not decided). Checklist C.3 vs A.2 inconsistency noted as an open item (docs/ not edited).
- concepts/bus-topology: new "On-site measurements" section; items 3, 5, 7 amended.
- entities/ekwhctrl1: port measurements; open questions (d), (e) amended.
- concepts/modbus-rs485-link: one line linking the polarity observation to the legend conflict (not resolved).
- index.md: bus-topology, firmware-architecture, modbus-rs485-link, ekwhctrl1 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site C.5 address 01, D.1 crossed wiring, node GND unconnected
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw), relayed by the orchestrator; wiring and GND are user decisions (orchestrator proposed crossed, user chose, "for now, let's see").
- concepts/firmware-architecture: s7 new "On-site C.5 / D.1 2026-11-28" entry (C.5 panel address = 01, matches `addr=1`, no `mb addr`; D.1 crossed: module A -> panel "B", module B -> panel "A"; fallback straight via the D.4 procedure, order reversed, a reordering of D.4, not a new rule; node GND not connected to "-"); old "Next" line struck. s8 polarity item: decided for the first attempt (crossed), outcome pending.
- concepts/bus-topology: on-site section (C.5, D.1 polarity, node GND) and item 5 amended.
- entities/ekwhctrl1: this-installation entry (address 01, wiring); open question (e) amended.
- concepts/device-addressing: this-installation line (address 01); `updated` bumped.
- index.md: bus-topology, firmware-architecture, device-addressing, ekwhctrl1 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.1 result / D.2: panel answers with crossed wiring
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; console captures `docs/phase1-probe/site-2026-11-28.log` and `site-2026-11-28-d.log`, project files, to go to raw after the trip), relayed by the orchestrator.
- concepts/firmware-architecture: s7 new "On-site D.1 result / D.2" entry (crossed wiring, node GND unconnected: panel answers FC03 at address 1, 9600 8N1; first wired boot's silence line not captured (hidden idf_monitor reconnected at ≈ 25 s), 103 OK lines after; monitor reopen reset the board (A.6); D.2 `mb status`: ONLINE, activity 0, dropped 0, stack min free 2768 B, `gap_bytes` 0, `max_byte_interval_us` 1046, faults 0; raw poll values; `dur_ms` 120–130; panel normal). s8 polarity item resolved for this installation (crossed works; legend reading still inferred).
- concepts/bus-topology: on-site "First answers" bullet; items 1, 1b, 5 answered / amended.
- entities/ekwhctrl1: answers at 01 on "A A B B -", crossed; open questions (b), (e) amended.
- concepts/device-addressing: address 01 confirmed by bus reply.
- concepts/register-map: new "First live values" section (session observation; scaled values derived; 104 / 201 not decoded).
- index.md: bus-topology, register-map, firmware-architecture, device-addressing, ekwhctrl1 summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.3 register sweep (`mb probe`, `mb regs`)
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-d.log`, project file, to go to raw after the trip), relayed by the orchestrator. Crossed wiring, address 1, FC03 qty 1.
- concepts/register-map: "First live values" rewritten as the full D.3 table (25 OK with raw/scaled, 7 exception 02: 001, 009, 015, 230, 234, 243, 244; no TIMEOUT / BADFRAME; `dur_ms` 120–130); printed-default comparison; star inference marked partly contradicted; **conflict** recorded: unstarred 230/234 raise exception 02. 218 LLO 30.0 > 219 LHI 20.0 recorded as observed.
- concepts/flag-registers: new "Observed values" section (104 `8802`, 105 `0000`, 201 `0083`, 009 exception 02), decoding derived from the p5 tables (bit 0 = LSB); **conflict** recorded: 104 bit 15 = 1 vs printed "0"; open items amended.
- concepts/web-restriction-flags: 247 = 0 observed; bit numbering still unconfirmed (needs a set flag).
- concepts/firmware-architecture: s7 new "On-site D.3" entry (exit item 4 answered, W14 register part OK, D.4 not needed, next D.5); old "Next: D.3" struck.
- concepts/bus-topology: on-site "Register sweep" bullet; item 4 answered.
- index.md: register-map, flag-registers, web-restriction-flags, firmware-architecture, bus-topology summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.5 FC03 qty > 1 (block reads)
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-d.log`, project file, to go to raw after the trip), relayed by the orchestrator. Crossed wiring, address 1.
- concepts/register-map: new "Block reads (D.5)" subsection (200 qty 4 OK `0001 0083 00a0 0118` = single reads, `dur_ms` 127; 000 qty 2 and 242 qty 4 exception 02 as a whole; standard Modbus behaviour marked external; 2b block-read consequence inferred).
- concepts/bus-topology: on-site "Block reads" bullet; item 1b qty > 1 answered (FC06 still open).
- concepts/firmware-architecture: s7 new "On-site D.5" entry (exit item 5 answered, 2b mapping note, panel normal, polling OK, next D.6 / D.7); old "Next: D.5" struck; s8 "FC03 qty > 1 unknown" struck and answered.
- index.md: bus-topology, register-map, firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.6, D.7 partial (standby -> on, setpoint up), one BADFRAME
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-d.log`, project file, to go to raw after the trip), relayed by the orchestrator; poll lines 104/201 at 450–461 s and the BADFRAME/RETRY pair spot-checked by local inspection of the capture; checklist D.8 / D.8a wording checked by local inspection of `docs/phase1-probe/checklist.md`.
- concepts/flag-registers: new "Standby transition observed" subsection (104 `8802` -> `8002`, 201 `0083` -> `0003` together at ≈ 455 s with the user's switch-on; 201 bit 7 and 104 bit 11 = standby confirmed by observation, bit 0 = LSB; 201 bits 0–2 = 3 with high fan, one data point; keypress time not timed); D.3 standby question answered; open item for fan order / on -> standby.
- concepts/register-map: new "Local keypress correlation (D.7)" subsection (setpoint up -> 008 and 231 both `0x00E1` = 22.5; T1 drift 18.0 -> 18.3).
- concepts/firmware-architecture: s7 new "On-site D.6 / D.7 (partial)" entry (exit item 9: nothing new, no WEB icon; start state ON / high fan / 22; standby -> on; setpoint up; one BADFRAME `T 460072` + RETRY OK, recorded not a STOP per D.8 / D.8a; capture-file lag tooling note); D.3 panel-state line answered; old "Next: D.6, D.7" struck.
- concepts/bus-topology: on-site bullet for D.6 / D.7 partial and the BADFRAME; section heading extended.
- concepts/web-restriction-flags: flag 0 row, no WEB icon while polled with 247 = 0.
- index.md: flag-registers, register-map, bus-topology, web-restriction-flags, firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.7 setpoint down and fan modes (201 bits 0–2)
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-d.log`, project file, to go to raw after the trip), relayed by the orchestrator (POLL 201 change times and MANUAL read times as read from the capture by the orchestrator).
- concepts/flag-registers: new "Fan mode observed" subsection (201 = 3 high, 1 low, 0 auto via fan button; 2 night via a different, unspecified control; fan button cycles high -> low -> auto -> high only; p5 names match if Silent = low and Maximum = high, inferred); fan-order open item closed; night control added as open.
- concepts/register-map: setpoint down 22.5 -> 22.0, 008 / 231 `0x00DC`; both follow local changes in 0.5 °C steps; 233 `0x0003` at ≈ 941 s.
- concepts/firmware-architecture: s7 new "On-site D.7 setpoint down + fan modes" entry incl. note for the EP2 fan mapping (4 values, panel cycle only 3; s5 EP2 plan Night -> Low / Silent -> Medium differs from the panel labels, recorded for the architect, s5 not changed); polling OK apart from the BADFRAME at 460072.
- index.md: register-map, flag-registers, firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site D.7 complete (fan restore, season 233, standby both directions)
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-d.log`, project file, to go to raw after the trip), MANUAL lines relayed by the orchestrator; POLL 104 / 201 / 233 / 000 and H lines checked by local inspection of the capture.
- concepts/register-map: keypress section marked complete; 233 observed 3 = heating, 5 = cooling (Italian reading inferred, 0 not observed); cooling duration user ≈ 1.5–2 min vs capture ≈ 65–75 s (discrepancy recorded); fan night -> high; end state ON / heating / high / 22.0; 233 notes bullet amended.
- concepts/flag-registers: standby both directions (201 bit 7; 104 bit 11 follows in both directions per capture, relay said first only: recorded); night -> high restore; new "Season and STAT bit 1" (104 bit 1 cleared while 233 = 5); on -> standby open item closed.
- concepts/firmware-architecture: s7 new "On-site D.7 complete" entry (exit item 8 answered; 2 more BADFRAMEs found in the capture at 1225072 (+ failed RETRY, DEGRADED -> ONLINE) and 1360072 (RETRY OK), all 3 on reg 000 ≈ 4–5 s after a panel state change, pattern inferred; next D.8 with snapshot schedule deviation: now ≈ 22 min and ≥ 60 min after boot, cumulative counters).
- index.md: register-map, flag-registers, firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | W4 amended (on-site flash, control test E this visit), 2b+3 plan started
No raw files added or changed. Source: user decisions on site, session 2026-11-28 (not in raw), relayed by the orchestrator; commit `c6e7dc5` of the site captures by local inspection (git log).
- concepts/firmware-architecture: s6 W4 row amended (write image flashed on site, B.W.1–B.W.8 on site with A/B open; OS5 still applies); s1 OS6 paragraph and roadmap (user: start the combined 2b+3 plan now, architect drafting for approval, specs after approval + site logs in raw + /capture; priority Matter asap, fewest steps); s7 new "On-site D.8 status and W4 change" entry (read-image D.8 so far: OK readings, `gap_bytes` 529 burst under architect analysis; 11-step procedure through E.0, E.1–E.9, D.9–D.11; write-image counters restart); s7 D.3 "E stays skipped" line marked superseded; s8 schedule-risk item updated.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | D.8 read-image gap_bytes analysis, rest-of-visit plan, combined 2b+3 plan approved (PR1–PR14)
- Source: session facts relayed by the orchestrator (architect analysis of `docs/phase1-probe/site-2026-11-28-d.log`, orchestrator visit plan, user approval of the architect's 2b+3 draft); not in raw. Counter lines (`gap_bytes` 0 / 1046 early, 529 / 120435 later, `mb stats` txns 3933, 0.1 %, latency line, the 4 BADFRAME T lines) spot-checked in the capture (local inspection). No raw file added or changed; no new source page.
- `concepts/firmware-architecture.md`: s1 roadmap (plan approved, tasks + gate + fallback), phase 2b note; s5 mapping amended in place (PR2–PR8, PR11; superseded v0.3 wording struck: SystemMode write order, 0.1 -> 0.5 °C rounding, FanModeSequence 2 -> 3, fan code mapping, PercentSetting 33/66 -> 50/100); s6 new table "Combined 2b+3 plan decisions PR1–PR14"; s7 task rows 020/021a/021b/022, 2b-B folded, 2b-C deferred, new entries "On-site D.8 read-image result and `gap_bytes` analysis" and "Rest-of-visit plan"; s8 S7 end-of-frame item decided (PR12), new open items (root cause gate PR13, 000 vs display / 242, Wi-Fi coverage, PR10 risk re-accepted, E-order deviation), schedule risk updated.
- `concepts/bus-topology.md`: D.8 soak bullet (unsolicited panel TX vs EMI open, D.9x, GND after the trip). `concepts/register-map.md`: "Production use" subsection. `concepts/flag-registers.md`: PR3 fan use pointer. `index.md` summaries updated.
- Recorded, not resolved: rest-of-visit order (E before D.9/D.10) vs checklist E ("after D.10", E.0.1).

## [2026-11-28] sync | on-site write image: flash incident, B.W (019 acceptance), E.0–E.5 (FC06 on 231 / 201)
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw; capture `docs/phase1-probe/site-2026-11-28-w.log`, project file, to go to raw later), console lines relayed and checked by the orchestrator; capture not re-read by the wiki agent.
- concepts/firmware-architecture: s7 new entry "On-site write image: flash, B.W, E.0–E.5" (incident: flashed with A/B connected, no observed effect; B.W.1 header at boot = console-race fix confirmed; B.W with A/B connected, B.W.2 replaced by D.2 re-check, stack 2592 B; E.0 armed at 520 s < W14 10 min, accepted by the orchestrator; E.3 PASS; E.5 silent / night / auto DONE, max WRITE + VERIFY BADFRAME -> FAIL, disarm, arm refused stale; user ended E, E.4 / E.6 not run); rest-of-visit outcome line; s6 W4 + W14 rows and 2b-P4 row annotated; s7 rows 019 (hardware acceptance) and 021b (partial E results); 019 verified facts, console-race and current-next notes updated; s8 new items (verify-after-settle policy for 021b / PR13, untested E.4 / E.6 / 0.1 °C / clamping, flash incident), B.W.7 and schedule items updated.
- concepts/register-map: new "FC06 writes" subsection (write-image start state; 231 FC06 accepted).
- concepts/flag-registers: new "Fan writes" subsection (201 RMW writes table); night write note updated.
- concepts/bus-topology: item 1b FC06 answered; on-site write-image bullet; section heading extended.
- index.md: four summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | on-site run complete: fan max correction (conflict), D.9, D.9x, D.10, D.11, phase-1 exit status; measurement log draft
No raw files added or changed. Source: user on site, session 2026-11-28 (not in raw), relayed by the orchestrator; capture `docs/phase1-probe/site-2026-11-28-w.log` (project file, to go to raw) read by the wiki agent (local inspection, grep / targeted reads), plus targeted re-reads of `site-2026-11-28.log` and `site-2026-11-28-d.log`.
- concepts/firmware-architecture: s1 status line (run complete, pointer to the exit table and the measurement-log draft); s7 "most likely landed" inference struck; new entries "On-site after E: 201 state, D.9, D.9x, D.10, D.11" and "Phase-1 exit status 2026-11-28" (items 1–11); count note on the first wired boot (217 POLL OK lines in the capture vs 103 relayed); D.8 addendum (`mb stats` at ≈ 50 min, polling to ≈ 65 min, no ≥ 60 min snapshot); current-status line; s8 items updated (panel-is-slave, PR13 root cause with D.9x, verify-after-settle, 201 final value, E-order executed) and new items (D.9 duration conflict, D.11 open points).
- concepts/bus-topology, concepts/register-map, concepts/flag-registers: fan max correction with conflict; D.9 / D.9x / D.10 / D.11 facts; 104 bit 12 / 105 bit 0 after the pause. index.md: four summaries.
- **Conflicts recorded, not resolved:** (1) user: `fan max` did not land vs capture: second arm `A 853783` + `fan auto` with `PRE 201 OK 0003` and `W 860722 DONE 201 0003 -> 0000` before the `mb regs` showing `0x0000`; (2) user: polling off > 300 s vs capture `H 1100942 STOPPED` -> `H 1238171 ONLINE` ≈ 137 s; (3) relay "103 OK lines" vs 217 in `site-2026-11-28.log`.
- New project file (not wiki, not raw): `docs/phase1-probe/measurement-log-2026-11-28.md`, filled copy of the template for the user's review before it goes to raw. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-28] capture | phase1-probe-2026-11-28-a-bench-c.log
New raw file (user copy of `docs/phase1-probe/site-2026-11-28.log`; byte-identical per the orchestrator's `cmp`). Read fully by the wiki agent.
- New `sources/phase1-probe-2026-11-28-a.md`: on-site B.16 (lines 7–124: header `fw=6654669-dirty`, 12 TIMEOUT txns, activity 0, stack 2768 B, `gap_bytes` 0) and first wired boot (lines 127–343, 217 POLL OK lines).
- Re-sourced: concepts/firmware-architecture (s7 B.16, D.1 result / D.2), concepts/bus-topology, concepts/register-map, entities/ekwhctrl1, entities/max485 (B.16 PASS), concepts/project-goal (status addendum). Front matter `sources` updated.
- Conflict kept: relay "103 OK lines" vs 217 in the capture (re-counted). Correction: register-map 000 `00b3` was labelled "D.2"; it appears only in this first wired boot.

## [2026-11-28] capture | phase1-probe-2026-11-28-b-read-image.log
New raw file (user copy of `docs/phase1-probe/site-2026-11-28-d.log`; byte-identical per the orchestrator's `cmp`). Every non-POLL-OK line and every per-register value change read by the wiki agent (local inspection, ANSI stripped, line numbers kept).
- New `sources/phase1-probe-2026-11-28-b.md`: D.2 status (lines 136–147), D.3 sweep (257–300) + `mb regs` (423–454), D.5 (582 / 590 / 601), D.6/D.7 change table with lines, BADFRAMEs (755–756, 1832–1836, 2004–2005), D.8 `mb stats` (4136–4140) and `gap_bytes` 529 snapshots (4177–4644); file cut off mid-line at `T 3907562`, no `mb poll off`.
- Verified against the wiki: sweep results / exceptions, block reads, 4 BADFRAME transactions in 3 episodes, gap_bytes 0 / 1046 and 529 / 120435, stats 3933 / 0.1 %, all D.7 transition times: **no discrepancy** apart from the wording/label fixes below.
- Re-sourced: concepts/firmware-architecture (s7 D.2–D.8, exit table evidence paragraph), concepts/register-map (raw 209–222 filled from the SWEEP lines), concepts/flag-registers, concepts/web-restriction-flags, concepts/device-addressing, concepts/bus-topology (items 1, 1b, 4, 5; D.8 bullet wording "4 BADFRAMEs ... each" corrected to 3 episodes; new spec-gate status note), entities/ekwhctrl1, concepts/modbus-rs485-link (stale "D.1 polarity pending" updated; FC03 qty > 1 observed).
- Open: W4 step-1 `mb poll off` + final D.8 snapshot not in the capture.

## [2026-11-28] capture | phase1-probe-2026-11-28-c-write-image.log
New raw file (user copy of `docs/phase1-probe/site-2026-11-28-w.log`; byte-identical per the orchestrator's `cmp`). All non-POLL-OK lines read by the wiki agent.
- New `sources/phase1-probe-2026-11-28-c.md`: boot / B.W (header at boot line 70, refusals 211 / 228, usage 244–246 / 271–273, stack 2592 B), E.0 stats 668 txns (585–625), E.2/E.3/E.5 event table (627–702) incl. second `A 853783 ARMED` and `W 860722 DONE 201 0003 -> 0000`, after-E `mb status` (stack 2512 B, `gap_bytes` 121) and `mb regs`, D.9 `H 1100942 STOPPED` -> `H 1238171 ONLINE` = 137.229 s, D.9x `gap_bytes` 198, D.10 (859–867). D.11 not in the capture.
- Verified against the wiki: E.3 / E.5 lines, the fan-max conflict lines, D.9 137 s, D.9x +77, D.10: **no discrepancy**. New facts added: after-E stack 2512 B; `fail 1` also on 000 / 008 / 201 in the after-E `mb regs`.
- Re-sourced: concepts/firmware-architecture (s7 write-image and after-E entries, 021b row "E results captured"), concepts/register-map "FC06 writes", concepts/flag-registers "Fan writes" / D.9 bits, concepts/bus-topology, entities/ekwhctrl1, concepts/modbus-rs485-link, concepts/project-goal.
- Conflicts kept (not resolved): `fan max` landed (user: no; capture: PRE 201 `0003` at 860135 before the second `fan auto`); D.9 pause user > 300 s vs capture 137 s. User statements (panel display, wiring, C.2–C.4, decisions, D.9x actions, D.11) stay attributed to the user. index.md: three source entries + four summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] capture | phase1-probe-2026-11-28-measurement-log.md
New raw file: the filled measurement log, reviewed by the user and copied from `docs/phase1-probe/measurement-log-2026-11-28.md` (byte-identical per the orchestrator). Read fully by the wiki agent (text only; no visual facts involved).
- New `sources/phase1-probe-2026-11-28-measurement-log.md`: provenance, capture-name mapping (site-2026-11-28*.log -> raw a/b/c; w0 and bench logs not in raw), key facts by section, differences vs wiki.
- Re-sourced user-reported facts (attribution kept) from "user, not in raw" to the new source: concepts/bus-topology (on-site C.2–C.5, D.1 GND, D.6, D.9, D.11; gate note: item 3 termination now in raw; items 3 and 5), entities/ekwhctrl1 (C.1–C.5, wiring), concepts/device-addressing (C.5), concepts/modbus-rs485-link (C.4 polarity, wiring), entities/max485 (on-site RO wiring), concepts/web-restriction-flags (D.6), concepts/firmware-architecture (s1 status, s7 C.1–C.5, D.1/D.2, D.6/D.7, write image, after E, D.11, exit table evidence, s8 termination), concepts/project-goal (status pointer), sources a/b/c (cross-links). Front matter `sources` updated on all of them.
- **Conflicts resolved (orchestrator corrections, session 2026-11-28, not in raw):** (1) `fan max` **landed**: "did not land" was an orchestrator inference relayed by mistake, not a user statement (the user only said the panel "followed the steps"); capture c `T 860135 PRE 201 OK 0003` before the second console `fan auto` is authoritative; echo and VERIFY garbled by a burst. Updated in flag-registers, register-map, firmware-architecture (s7, s8), bus-topology, source c. The raw measurement log still carries the relay error (lines 163, 173, 292, 299); recorded on its source page, raw unchanged. (2) First wired boot: 217 POLL OK lines per capture a; "103" was an orchestrator relay miscount.
- **Conflict kept:** D.9 pause: user "the 5 min pause" (orchestrator) / "> 300 s" (measurement log line 131) vs capture 137.229 s; the capture is the measurement. Exit item 10 now "partly answered" (panel normal ≈ 2.3 min without polling); > 300 s open, re-check with the production image (022).
- **Open point answered:** no final read-image D.8 snapshot: the monitor was killed (`kill 487279`, port lock) before a final `mb poll off` / snapshot; last counters at T ≈ 2996 s (`mb stats`) and T ≈ 3021–3307 s (`mb status`); polling ran to ≈ T 3907 s without further errors in the POLL lines (orchestrator, session). Recorded on source b and firmware-architecture s7.
- Measurement log vs wiki: no value conflicts beyond the two above; new details (D.7 / E wall-clock times, E.0 snapshots ≤ 5.2 min apart, on-site write build not separately verified, DE not measured at B.W.6, fancoil after D.11 not recorded) recorded on the source page.
- index.md: new source entry; summaries of source c, bus-topology, flag-registers, firmware-architecture. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | user decisions on specs 020 / 021a, task status, site controller
User decisions (session 2026-11-28, not in raw; decision texts from `tasks/020-matter-bus-image-read-mapping.md` and `tasks/021a-matter-write-policy-pure.md`, approved as recommended, relayed by the orchestrator).
- concepts/firmware-architecture s6: new subsections "Spec 020 decisions B1–B7" and "Spec 021a decisions V1–V9 + minor defaults"; PR6 row marked amended by V1–V3 (≥ 15 s spacing, verify-after-settle +15 / +20 / +25 s, latch after 3 consecutive failures). Reason recorded with capture c lines 672–687 (`H 744432 ONLINE`). B6 / B7 linked to s8 016 (b) / (a) as *inferred*.
- s7: 020 and 021a Part A being implemented in parallel by `firmware-dev`; 021b (R1–R3) and 022 (P13, I1–I5) specs written, decisions not yet taken.
- s8: verify-after-settle item marked decided (V1 / V2); new open item: Matter controller on site (Home Assistant not on the fancoil site's network, user); user wants to test on site today.
- Minor discrepancy recorded, not resolved: orchestrator "fan max written 5.6 s after fan auto" vs capture c WRITE-to-WRITE 5.77 s (DONE-to-WRITE 5.41 s), local inspection.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | site Matter controller: SmartThings
User statement (session 2026-11-28, not in raw, relayed by the orchestrator).
- concepts/dev-environment "Matter controllers": new row "SmartThings on site": final site controller is the site's Samsung SmartThings hub (SmartThings app); user earlier commissioned a test Matter thermostat on an ESP32-S3 into this hub with no special steps remembered (no Developer Workspace / developer mode); that device is no longer in SmartThings. *Inferred:* hub likely accepts test-DAC VID 0xFFF1 devices.
- **Tension recorded, not resolved:** user memory (no special steps) vs existing row "Developer Workspace registration typically required" (external, unverified).
- concepts/firmware-architecture s8 "Matter controller on site": update appended (SmartThings decided as site controller; open: architect research on SmartThings commissioning and Thermostat + Fan Control support, on-site acceptance).
- index.md: dev-environment and firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | SmartThings commissioning research, NVS correction
Architect research 2026-11-28 (external / code-verified / uncertain as marked) and orchestrator correction (local inspection), relayed by the orchestrator; not in raw.
- concepts/dev-environment: "SmartThings" row corrected (registration not required for generic fingerprints, uncertified prompt expected, external; fallbacks uncertain); the recorded tension with the user's memory **resolved** (research agrees with the user); new row "SmartThings commissioning gotchas"; 2a acceptance row annotated; flashing section: erase-flash before 020 + superseded note.
- concepts/firmware-architecture s5: Commissioning code-verified data (codes printed at kServerReady with 0 fabrics, test passcode 20202021 / discriminator 3840, expected codes uncertain, BLE window ~15 min external, BOOT 5 s factory reset, D6 never run, CHIP default Basic Information names); new subsection "SmartThings rendering" (one device, profile, heat/cool/off, fan off/low/high/auto, FeatureMap 0x2 check, Abs limits UX issue). s6: D11, PR11, 2a-5 annotated. s7: new entry "SmartThings commissioning plan and NVS correction" (on-site procedure). s8: SmartThings item updated; new open items (Abs limits optional decision (a)/(b), default b, user not asked; FeatureMap / D6 checks); superseded NVS item.
- **Correction:** "flashing the phase-1 image keeps the Matter NVS / HA pairing (inferred)" is wrong (phase-1 app at 0x10000 overwrote Matter NVS 0x10000–0x15000). The statement was found only in RESUME.md history (git `357ae5e`), not in the current wiki pages or current RESUME; marked superseded in dev-environment, firmware-architecture s7/s8 and RESUME.
- index.md: dev-environment and firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | 020 done, 021b R1–R3 and 022 P13 decided
User decisions (session 2026-11-28, not in raw; approved as recommended in `tasks/021b-matter-write-integration.md` / `tasks/022-install-acceptance-checklist.md`) and session facts (`firmware-reviewer` / `build-verifier` reports), relayed by the orchestrator.
- concepts/firmware-architecture s6: new subsection "Spec 021b decisions R1–R3 and spec 022 decision P13"; PR7 row marked amended by R1 (hold ≤ 60 s until the write's final result); PR13 row marked refined by P13 (acceptance criteria, root cause not required; else flash `build_ro` in the same visit).
- s7: 020 done `8a643a6` (reviewer GO, no blocker/major; build-verifier pass: BUS image 0x1b9ae0 43 %, no write symbols, Matter host 85/0/0, phase-1 host 252/0/0, read image unchanged); 021a Part A done in the same commit; 021a Part B + 021b being implemented by `firmware-dev`; 022 not started, I1–I5 open.
- s8: 020 reviewer minors (1)–(4) as open items (dead `fan_ep` initial_config; defaults pushed before first poll -> transient values + 2–3 NVS writes per boot; PRE_UPDATE rejection to verify on device; SIM/BUS share `daikin_matter_skeleton.bin` + version = OS5 hazard); on-device checks for 020 (EP2 FeatureMap 0x2).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | 020 on site + SmartThings commissioning
User statements and session facts relayed by the orchestrator; console captures `docs/phase1-probe/matter-2026-11-28.log` (M1) and `matter-2026-11-28-b.log` (M2) read directly (project files, not yet in raw; to be captured once copied to raw).
- concepts/firmware-architecture s7: task table 020 row "flashed on site 2026-11-28"; new entry "020 on site + SmartThings commissioning 2026-11-28" (clean worktree build `~/dmt-020`, erase-flash, boot with A/B open, codes, commissioning in M1 while OFFLINE, reboot with A/B crossed: fabric retrieved, ONLINE, polls OK, counters, registers, `map show` matches panel; SmartThings: one device, values match). s5 Commissioning: expected test codes confirmed. s8: "Matter controller on site" closed as a decision item; SmartThings checks item updated (codes confirmed; FeatureMap, D6 still open); new open items: two EP1 0x0011 WriteRequests rejected in M1 not reported by the user; fabric kept on 021b flash without erase to confirm.
- concepts/dev-environment "Matter controllers": SmartThings on site row: commissioned successfully.
- index.md: dev-environment and firmware-architecture summaries. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | 020 read checks from SmartThings
User report (session 2026-11-28, on site, 020 image, not in raw), relayed by the orchestrator; no console capture for these checks.
- concepts/firmware-architecture s7 entry "020 on site + SmartThings commissioning 2026-11-28": new bullet "Read checks from the SmartThings app": (1) panel setpoint +0.5 and back appeared, (2) panel fan High -> Low -> High appeared, (3) panel standby -> app Off, ON -> Heat, (4) app setpoint write rejected, panel unchanged; all OK; update delays not reported; read path panel -> Modbus -> Matter -> SmartThings verified end to end (user-reported). Exit item 10 > 300 s re-check skipped by the user. "Next" bullet updated.
- s8: on-device checks for 020 (EP2 FeatureMap and EP2 write rejection still open); 0x0011 writes item: still not answered; D.9 duration item: re-check skipped, open; "Matter controller on site": read checks done, step (7) details still not recorded.
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | 021a Part B + 021b on branch, review findings
Session facts relayed by the orchestrator (not in raw).
- concepts/firmware-architecture s7: task rows 021a (Part B on `wip/021b` `8aafafa`) and 021b (implemented on branch, build-verifier partial PASS, reviewer CONDITIONAL GO, not flashed); new entry "021a Part B + 021b on branch 2026-11-28" (verifier results, reviewer conditions, findings F1–F5/F8/F9, partial fixes branch `541b8ab`, on-site build worktree `~/dmt-021b`, flash commands, expected boot lines).
- s8: new open item (second verifier run, unfinished fixes, F3 amends R1, F4 amends 021a MW2, flash + 022 W tests, merge, logs to raw).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-28] sync | 021b fixes F1–F5 + F9, delta review, decisions F5 / m1 / m2
Session facts and user decisions (session 2026-11-28, not in raw), relayed by the orchestrator.
- concepts/firmware-architecture s6: new subsection "021b fix decisions F5, m1, m2" (F5 strict reject of unrounded out-of-limit setpoints kept; m1 align gate spacing reference with the guard timestamp + e2e gate-refusal test; m2 flicker window accepted, observe on site).
- s7: task row 021b annotated; entry "021a Part B + 021b on branch 2026-11-28" extended (user had not built `~/dmt-021b` at session start, build commands given, board on 020; F1–F5 + F9 on local `wip/021b-fixes` in `~/dmt-021b-fix` from `541b8ab`, uncommitted, dev-reported tests 262/0/0, 104/0/0, guards bus-write / bus, self-tests 407 / 186; F1–F5 details; reviewer delta GO with minors m1 / m2 + nit; build-verifier BLOCKED by tooling, deps registry-only by file read; next steps).
- s8: 021b open item updated (remaining: m1 fix, verifier re-run, m1 delta check, image choice, commit; m2 observation; nit).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-29] sync | 021b m1 fix, reviewer m1 delta, build-verifier re-run
Session facts (session 2026-11-29, not in raw), relayed by the orchestrator.
- concepts/firmware-architecture s6 "021b fix decisions F5, m1, m2": m1 row marked implemented 2026-11-29.
- s7: task row 021b (m1 implemented, verifier full PASS, still uncommitted); entry "021a Part B + 021b on branch 2026-11-28": old "Next" struck, new bullet "Session 2026-11-29" (m1 change `link_write` -> `txn->t_start_ms` to `mwrite_gate_write`, gate a/b e2e tests via test hook `g_gate_age_ms`, dev deviation; reviewer m1 delta GO + minors; build-verifier full re-run PASS: guards bus-write / bus, bins 0x1bc950 / 0x1b9c80 57 % free, flash_args, nm, host 264/0/0 + 104/0/0, lint 407 / 186, failure proofs, deps registry-only, diff scope 19 files +457/-60; clang-tidy not run; build_ro dir-name deviation; tooling note; status).
- s8: 021b open item updated (m1 / verifier / reviewer check done; remaining: image choice, commit / push, m1 reviewer minors, m2 observation, rest unchanged).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-29] sync | 021b fixes committed 9f5edea, fixes build chosen for flashing
User decisions and session facts (session 2026-11-29, not in raw), relayed by the orchestrator.
- concepts/firmware-architecture s7: task row 021b (committed + pushed `wip/021b-fixes` = `9f5edea` on `541b8ab` on `8aafafa`; user chose the fixes build); entry "021a Part B + 021b on branch 2026-11-28": old status bullet struck, new bullet "Session 2026-11-29, user decisions + commit" (decisions, commit, `541b8ab` / `wip/021b-fixes-partial` warning scope, `8aafafa` 2nd verifier run superseded not verified, flash source `~/dmt-021b-fix` with build / flash commands and expected boot / header lines, extra on-site observations m2 + `link_write` wiring, merge after acceptance).
- s8: 021b open item (2nd verifier run superseded, not verified; commit / image choice done; merge target `wip/021b-fixes`).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-29] sync | 021b fixes builds OK, on-site flash postponed
Session facts (session 2026-11-29, not in raw), relayed by the orchestrator.
- concepts/firmware-architecture s7: new bullet "Session 2026-11-29, builds + postponement" in entry "021a Part B + 021b on branch 2026-11-28" (read-only worktree check `~/dmt-021b-fix` at `9f5edea`, clean, managed_components present, sdkconfig has `CONFIG_DMT_SOURCE_BUS=y` + `CONFIG_DMT_MATTER_WRITE=y`; both images built, guards `bus-write` / `bus`; flash + control tests postponed, user off site, board still on 020; remaining steps unchanged); task row 021b status updated.
- s8: 021b open item (builds done, flash + tests postponed).
- index.md: firmware-architecture summary. Not changed: `raw/`, `firmware/`, `tasks/`, RESUME.md (already consistent, commit `fa1af2a`). Not committed.

## [2026-11-29] capture | hw-power: new track page node-power-supply, D1 conflict
Tag: `hw-power` (separate hardware track, not SW). Facts from the `datasheet-reader` report 2026-11-29 (visually verified, PDF pages read as images) on existing raw files; user answers 2026-11-29 (user-reported, not in raw), relayed by the orchestrator.
- concepts/node-power-supply: new page (goal / scope, user constraints and answers, facts from WROOM datasheet, board schematic, MAX485 datasheet, both N420384A manuals; conflict D1; gaps / open questions; options: architect evaluation pending; decisions: none).
- entities/ekwhctrl1: note on the "L/N supply" claim (not supported by raw, D1), user report kept; link to node-power-supply.
- entities/yd-esp32-s3-coreboard: link to node-power-supply from Power path.
- index.md: node-power-supply added under Concepts; ekwhctrl1 summary notes D1.
- RESUME.md: new section "Hardware track: node power (hw-power)" with own start prompt; pointer line to the two tracks. Firmware "Next" / start prompt unchanged. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-11-29] sync | hw-power: architect options evaluation recorded
Tag: `hw-power`. Architect evaluation 2026-11-29 (proposal, not decided), relayed by the orchestrator (not in raw). Standards / products marked *(external)*, derived values *(inferred)*.
- concepts/node-power-supply: "Options" placeholder replaced (input choice: USB-C COM preferred, J1-21 fallback without soldering (inferred, bench test open), 3V3 rejected; supply sizing, CC, heat; options table A / A' / B / C / D / E; batteries, Wi-Fi, separation; ranking per location a / b / c; risks). Gaps items 11–17 added (on-site / bench checks). Clarification: the orchestrator's brief had wrongly said J1-21 needs "IN-OUT" closed; the wiki was right, no conflict.
- index.md: node-power-supply summary. RESUME.md: hw-power section only. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.
- Correction (2026-11-29): option (c) "never from the fancoil PCB terminals" was wrongly labelled a user decision; reworded as architect recommendation (proposal), label removed, Gaps item 18 added (open user decision: does tapping the fancoil mains feed upstream count as "touching the fancoil"?).

## [2026-11-30] capture | production: productization plan approved, PD1–PD13
Tag: `production` (new separate track, next to SW and hw-power). Architect proposal 2026-11-30, approved by the user 2026-11-30 (recommended option everywhere); session material relayed by the orchestrator, not in raw. Partition / sdkconfig facts = orchestrator local inspection 2026-11-30 in `~/dmt-021b-fix` @ `9f5edea` (not in raw). One raw citation: MAX485 5 V supply rating ([[sources/max485-datasheet]] p2).
- concepts/productization: new page (goal / scope, plan A–G, decisions PD1–PD13, gates, risks / open items, status). Change of plan vs D23 recorded (MAX485-M = current build, MAX3485 = option; D23 not rewritten). Open question Q1: phy partition size / end vs 0x16000 not relayed.
- concepts/firmware-architecture s8: "Related tracks" line (hw-power, production).
- concepts/node-power-supply: link to productization in Goal / scope.
- index.md: productization added under Concepts.
- RESUME.md: pointer line "Three tracks", new section "Production track (productization)" with own start prompt; SW start prompt state line updated to 2026-11-30. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-11-30] sync | production: specs 023–027 approved, product-dev agent, D23 amended, reset-button finding
- Source: session facts and user decisions 2026-11-30 relayed by the orchestrator (not in raw); spec identifiers checked against `tasks/023`–`027` (local inspection). No raw file changed.
- concepts/productization: new section "Task specs 023–027" (table, user decisions 024 F1 / F3, 023 V1, all others as recommended incl. F2 / F4 / V4 / F6); V4 one `flash_args` noted as differing from plan A; spec gates added; PD13 marked done (product-dev agent); Q1 answered (phy_init 0x15000 / 0x1000 ends at 0x16000, 0x16000–0x1FFFF free; 024 A0.1 re-checks); reset-button safety finding (open, inferred; provisional rule: factory reset only with A/B disconnected until 024 T1.5; fix on release if download mode); D23 conflict note removed and replaced by D23 amended 2026-11-30; `docs/BOM.md` -> `docs/hardware/BOM.md` wiki follow-up note; risks and status updated.
- concepts/firmware-architecture: D23 row amended 2026-11-30 (MAX485-M = current build module, MAX3485 = kept 3.3 V option, not the committed deployment module; user quote); s4 module-replacement bullet, s1 roadmap item 4 and s8 MAX3485 item annotated (incl. BOM.md move note); s8 new open item: factory reset restarts with GPIO0 held.
- index.md: firmware-architecture and productization summaries updated.
- RESUME.md: Project line (D23 amended), hard rules (provisional factory-reset rule), production section (last step, status, next steps, start prompt).
- Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`, `.claude/`. Not committed.
- Consistency fix (2026-11-30): entities/max485 (status note + `updated`) and its index.md summary aligned with D23 amended 2026-11-30 (MAX485-M = current build module, MAX3485 = kept 3.3 V option); firmware-architecture s6 OS1 and PR10 rows annotated "superseded in part by D23 amended 2026-11-30" (history not rewritten). Not committed.
- Addendum (2026-11-30): concepts/productization B target settings narrowed per spec 024 F3 / A1 (factory commissionable provider, explicit `EXAMPLE_DAC_PROVIDER=y` since the default flips to `FACTORY_PARTITION_DAC_PROVIDER` (esp_matter Kconfig:30-40, architect code-read, not in raw), no device-instance-info provider, label `"fctry"`, test setup params off, `TEST_SN` unchanged); `FACTORY_DEVICE_INSTANCE_INFO_PROVIDER=y` struck as superseded by 024 F3; TBDs A0.2c2 (controller serial expected `TEST_SN`, inferred) and A0.2c3 (no runtime-written chip-factory key in nvs) added. 023 V1 numbering and product-dev already present. Not committed.

## [2026-12-01] sync | production: 025 draft and 026 partial written, BOM path moved
- Tag: `production`. Source: session facts 2026-12-01 relayed by the orchestrator (not in raw). No raw file changed.
- concepts/productization: status entry 2026-12-01 (025 draft written, 11 installer-guide hard rules fact-checked PASS; re-sync items: "panel works alone" citation -> spec 022 F.3, grep boot-line strings, install-checklist `TBD (022)`, "today's code: 5 s" kept; 026 partial written, pin tables + both YAML orchestrator-checked PASS vs s4 / s8 "Wiring", firmware-reviewer H3 pending, SVG render pending WireViz / Graphviz install, worksheet rows W9 / W10 and rules-box rule 8 accepted deviations, 027 parameter names `TBD (027)`; measurement worksheet ready). Plan A BOM-move follow-up marked done (staged rename, uncommitted).
- concepts/firmware-architecture: s1 roadmap item 4 and s8 D23 note now reference `docs/hardware/BOM.md`.
- index.md: productization summary updated (BOM move note replaced by 2026-12-01 status).
- RESUME.md: production section only (last step, status, next, start prompt). Historical log entries unchanged. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`, `hardware/`, `production/`. Not committed.

## [2026-12-01] sync | production: firmware-reviewer H3 on 026 done, should-fixes applied
- Tag: `production`. Source: session facts 2026-12-01 relayed by the orchestrator (not in raw). No raw file changed.
- concepts/productization: 2026-12-01 status entry, "H3 pending" struck and replaced by the H3 result (approved for a builder after the should-fixes, no blocker; pins = wiki = Kconfig defaults TX 5 / RX 4 / DE 6; no avoid-list pin), should-fixes (1)–(5) and nits applied by product-dev and orchestrator-verified (both YAML 12 identical connections, PyYAML reference check PASS); reviewer nit 6 (no PE source) recorded as wrong, source = [[concepts/node-power-supply]] s4 Risks "Floating GND". SVG render still pending.
- index.md: productization summary (H3 done). RESUME.md: production section only (last step, next list re-lettered (a)–(f), start prompt). Not changed: SW / hw-power sections, `raw/`, `firmware/`, `tasks/`, `docs/`, `hardware/`, `production/`. Not committed.

## [2026-12-01] sync | production: 025 / 026 partial committed, wiring SVGs rendered
- Tag: `production`. Source: session facts 2026-12-01 relayed by the orchestrator (not in raw). No raw file changed.
- concepts/productization: 2026-12-01 status entry: user commits on `main`, not pushed (`bedc52b` 025 draft, `abd6f55` 026 partial incl. BOM `git mv` -> 026 acceptance 1 met via `git log --follow`, `c931f6f` wiki + RESUME); "uncommitted" note struck. "SVG render not done" struck and replaced: WireViz 0.4.1 + Graphviz 2.43.0 installed by the user, `product-dev` rendered `wiring.svg` / `wiring-max3485.svg`, YAML accepted unchanged (flow-style connection sets and `category: bundle` confirmed), extra outputs deleted, re-render byte-identical, `wiring.md` links the SVGs (H1), orchestrator check of CP "DO NOT CONNECT" / 10 kΩ / crossed-pair note in both SVGs PASS; 026 acceptance 3 met; SVGs + `wiring.md` edit uncommitted.
- index.md: productization summary ("SVG render pending" replaced). RESUME.md: production section only (last step, status, next (a)–(e), start prompt). Not changed: SW / hw-power sections, `raw/`, `firmware/`, `tasks/`, `docs/`, `hardware/`, `production/`. Not committed.

## [2026-12-01] sync | production: user decision on "today's code: 5 s", 8f75523 recorded
- Tag: `production`. Source: user decision 2026-12-01 and commit facts relayed by the orchestrator (not in raw). No raw file changed.
- concepts/productization: 2026-12-01 status entry: the "today's code: 5 s" item (open for the user to confirm) marked **decided (user, 2026-12-01)**: `docs/user-guide.md` keeps "today's code: 5 s" next to `TBD (024 T1.5)` for the factory-reset hold time, as spec 025 asks; revisited at the 025 re-sync after 024 T1.5. "Uncommitted" notes for the SVGs + `wiring.md` edit struck; committed as `8f75523` (with wiki / RESUME; not pushed).
- index.md: productization summary (8f75523, decision). RESUME.md: production section only (last step, status, next re-lettered (a)–(d) with old (a) "commit the SVGs" removed as done, start prompt). Not changed: SW / hw-power sections, `raw/`, `firmware/`, `tasks/`, `docs/`, `hardware/`, `production/`. Not committed.

## [2026-12-01] sync | production: production-track commits pushed, BOM move committed
- Tag: `production`. Source: session facts relayed by the orchestrator (not in raw): `bedc52b`, `abd6f55`, `c931f6f`, `8f75523`, `4031b0c` pushed to origin/main (push `ede8e2f..4031b0c`, user request 2026-12-01); the `git mv docs/BOM.md docs/hardware/BOM.md` is committed in `abd6f55`. No raw file changed.
- concepts/firmware-architecture: s1 roadmap item 4 and s8 D23 note: "staged rename, not yet committed" struck; committed in `abd6f55`, pushed (historical wording kept).
- concepts/productization: plan C follow-up note (staged rename / `git log --follow` caveat struck), 2026-12-01 status entry ("not pushed" struck, new "Pushed" bullet listing all five commits), 026-partial bullet annotated "committed in `abd6f55`".
- index.md: productization summary (rename committed, pushed). RESUME.md: production section only (last step, status, start prompt). Not changed: SW / hw-power sections, `raw/`, `firmware/`. Not committed.

## [2026-12-01] sync | production: RESUME production start prompt head corrected 4031b0c -> 8376208 (status sync pushed; RESUME only, no wiki page changed, not committed)

## [2026-12-01] sync | production: RESUME Status head corrected to 8376208; enclosure placement options discussed (proposal, nothing decided, no wiki page changed, not committed)

## [2026-12-01] sync | production: RESUME production section updated (3dd3385 pushed; user shortlist 3/4/5 + 3D-print preference; architect evaluation recommends option 4, then 5; external PDFs flagged as not in raw; awaiting user decisions 1-8; no wiki page changed, not committed)

## [2026-12-01] capture | production: N420250A-06 installation manual + EKWHCTRL Modbus quick reference r03
- Tag: `capture`, `production`. Raw files (added by the user, D-P4): `EKRTCTRL(1.2).EKWHCTRL(0.1).EKPCBO.EKPCB4S.EKPCB10_Installation manual_N420250A-06_English.pdf` (Doc A, 28 pp) and `Daikin B32 and M6-Modbus_quick reference guide_20210527r03 1_English.pdf` (Doc B, 8 pp). The two `:Zone.Identifier` files are Windows metadata, not sources (not captured). Facts from the `datasheet-reader` report 2026-12-01 (all pages rendered and read as images; PDF page = printed page); wiki-keeper text-layer spot check only (page counts, a few quotes, Doc B p5 / p8 action lists).
- New: sources/n420250a-installation-manual, sources/ekwhctrl-modbus-quick-reference-r03.
- Updated: entities/ekwhctrl1 (new section: FAN COIL / PC labels, PC port, 5 V DC supply, sensors, mounting, location rule, no dimensions; (b) / (d) notes), entities/ekwhctrl0 (rewritten with sourced facts), entities/inn-fr-b32 (N540022B = INN-FR-B32 = EKWHCTRL0 board, inferred), entities/ekrtctrl1 (pointer), concepts/register-map (new section "Quick reference r03": regs 18, 20, 198, 199; C1, C2, C3, C7, E5), concepts/flag-registers (side-by-side 104 / 105 / 201 tables; C4, C5, C6 with the 300 s inference revised), concepts/modbus-rs485-link (E1 port backed by two sources, C1, E3, 30 vs 50 units conflict, E4), concepts/device-addressing (reg 200 "Modbus slave address", C8), concepts/bus-topology (new section + SW-track open items; items 1b / 2 annotated), concepts/node-power-supply (Facts N420250A, D1 update, Gap 1 answered from raw; D1 kept open on wall-box mains), concepts/productization (E: raw support for the 3a concerns, no dimensions).
- Conflicts recorded (none resolved): C1 FC03 max 3 vs qty 4 OK on site; C2 18 T_AIR vs 000 T1; C3 233 default auto vs 3; C4 105 bits 11–13; C5 104 bit 10; C6 timeout scope (inference revised); C7 offset −9…+12 vs ±12.0; C8 address / setup procedure; 30 vs 50 units per panel.
- **For the SW track** (flagged on bus-topology, modbus-rs485-link, register-map; no firmware decision): FC03 ≤ 3 registers, 150 ms minimum between commands, regs 18 / 20 never read, 198 / 199 never read.
- index.md: two sources added, ten summaries extended. Not changed: `raw/`, `firmware/`, `concepts/firmware-architecture.md`. Not committed.

## [2026-12-01] sync | production: user decisions D-P1–D-P4 (enclosure placement option 4, worksheet rows)
- Tag: `production` (also touches the `hw-power` page: location decision; the hw-power section of RESUME was not edited, per the caller). Source: user decisions 2026-12-01 (AskUserQuestion, relayed by the orchestrator, not in raw); architect evaluation 2026-12-01 (proposal); worksheet row IDs re-checked by local inspection of `docs/hardware/measurement-worksheet.md` (W6.11–W6.14, W11.1–W11.9; 8 required / 5 optional).
- concepts/productization: E placement decided (option 4; options 3a / 3b / 4 / 5 and ranking 4, 5, 3b, 3a; no manufacturer CAD found, external; Doc A has no dimensions); new section "Decisions D-P1–D-P4"; Gates: 027 location condition met, worksheet required rows + supply option still open; Risks and Status updated.
- concepts/node-power-supply: Decisions: location = printed surface case next to / below the panel (option 4); supply option still undecided; heat-source note (N420250A p11, inferred relevance). Gaps item 10 struck (decided).
- index.md: productization and node-power-supply summaries. RESUME.md: production section only (last step, status, next, start prompt). Not changed: SW / hw-power sections of RESUME, `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-12-01] capture | production: EKWHCTRL1 panel photos 20261128_184923.jpg + 20261128_185009.jpg
- Tag: `capture`, `production`. Raw files: `20261128_184923.jpg` (photo 1) and `20261128_185009.jpg` (photo 2), user photos of the opened panel and its base plate (user statement 2026-12-01, relayed by the orchestrator). Facts from the `datasheet-reader` report 2026-12-01 (images read visually, EXIF read); wiki-keeper viewed both images, consistent. Older `20261107_192127.jpg` was already captured (sources/max485-module-photo); not re-captured.
- New: sources/ekwhctrl1-panel-photos-2026-11-28.
- Updated: entities/ekwhctrl1 (new section "Panel photos 2026-11-28"; terminal-block inference marked photo-confirmed; open question (f) red/white pair still landed?), concepts/bus-topology (A / B state after the run, open; D11 record unchanged), concepts/productization (E: which worksheet rows the photos inform; required rows W6.12, W11.1, W11.4–W11.9 still to be measured by the user), concepts/node-power-supply (Gap 12: round box / hole suggested, W6.11 unmeasured), sources/n420250a-installation-manual (p11 / p12 photo confirmation), sources/max485-module-photo (same-colour pair, back-link).
- Conflicts: none between sources. Tension recorded, not resolved: photos at 18:49–18:50 show the pair landed on the panel vs measurement-log D11 "A/B disconnected" (probably the node end, inferred). Photo values do not fill `docs/hardware/measurement-worksheet.md`.
- index.md: one source added, five summaries extended. RESUME.md: production section, Last step only. Not changed: `raw/`, `firmware/`, `docs/`, `tasks/`, earlier records. Not committed.

## [2026-12-01] capture | production: user answers on A/B pair state and 027 gate (D-P5)
- Tag: `capture`, `production`. Source: user answers 2026-12-01 (AskUserQuestion, relayed by the orchestrator; not in raw). (1) The red/white node pair has since been removed from the panel; nothing of the node is landed today; "nothing is connected to A A B B -" holds again. (2) D-P5: spec 027 waits for the hw-power location (D-P1 option 4, decided) + the filled measurement worksheet; the supply option is not a 027 gate; power-cable entry stays a parameter, default USB-C "COM", until the supply option is chosen.
- Updated: entities/ekwhctrl1 (f) (current state answered; photo-vs-D11 mismatch kept as history, "A/B disconnected" probably the node end, inferred; 2026-11-28 terminals historically open, no longer safety-relevant), concepts/bus-topology (A / B state after the run), sources/ekwhctrl1-panel-photos-2026-11-28 (A / B section), concepts/productization (D-P5 added to decisions; Gates ambiguity resolved, struck through, not deleted). index.md: four summaries adjusted. RESUME.md: production section only.
- Conflicts: none new; the photo-vs-D11 tension stays recorded. Not changed: `raw/`, `firmware/`, `docs/`, `tasks/`, earlier records. Not committed.

## [2026-12-01] capture | hw-power: user answers on socket, wall-box mains and supply preference
- Tag: `capture`, `hw-power`. Source: user answers 2026-12-01 (AskUserQuestion, relayed by the orchestrator; not in raw).
- Updated: concepts/node-power-supply (User constraints: nearest socket not determined, user prefers wall-box 230 V if possible (quote); mains in wall box "don't know yet"; user leans to option A, preference only. Gaps 2 / 11 / 13 annotated; Gap 18 struck and marked moot by consequence of D-P1 (location (c) not chosen), not a user ruling. Conflict D1: user answer added, stays open. Decisions: supply still undecided; user preference A; architect evaluation of wall-box-fed supplies requested, pending). RESUME.md: hw-power section only.
- Conflicts: none new; D1 open. index.md: node-power-supply summary extended. Not changed: `raw/`, `firmware/`, `tasks/`. Not committed.

## [2026-12-01] capture | hw-power: architect evaluation of wall-box 230 V supplies + user decisions H1–H4
- Tag: `capture`, `hw-power`. Sources: architect evaluation 2026-12-01 (proposal, relayed by the orchestrator; product / standard facts external, not in raw, not verified by the wiki-keeper); user decisions H1–H4 2026-12-01 (AskUserQuestion, relayed by the orchestrator, not in raw). Raw cited (already captured): N420250A p4 / p9 / p11 / p13, N420384A p3, panel photos W11.4 / W11.6 / W11.9. Worksheet row IDs checked by local inspection of `docs/hardware/measurement-worksheet.md`.
- concepts/node-power-supply: new Options §5 (site constraints 0.1–0.4, architectures (i)–(v) with ranking (iv), (iii), (v), example products with URLs, excluded PCB-pin modules, fallbacks F1–F3, on-site checklist 1–8 mapped to Gaps and worksheet rows); §2 row A corrected (0.5: no IRM-05/10 "ST" variant; old wording kept struck through); §3 (c) annotated (Gap 18 moot, not a user ruling); Gaps 17 annotated, new Gaps 19 (base removable without lifting a wire) and 20 (insert product / switch range); Decisions: H1–H4 added, "supply still undecided" and the A preference marked superseded; open: beside vs below, protection, 4.75 V margin, D1.
- concepts/productization: D-P5 block gets a cross-reference to H2 (BOM / installer guide consumers; 027 default USB-C COM, D-P5 unchanged).
- index.md: node-power-supply and productization summaries. RESUME.md: hw-power section only.
- Conflicts: none between sources. Correction recorded (row A product names vs current datasheets, external). User choice (B / iv) differs from the earlier user preference (A); recorded as superseded, not a conflict. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.
- Addendum (same session): local inspection found `tasks/026-hardware-bom-wiring.md` "Amendment 2026-12-01 (2): hw-power rows (user H1-H4)" already written by the architect (uncommitted, not edited here); H4 on node-power-supply and RESUME Next 4 state this; worksheet edit (W6.15, re-labels) still pending.

## [2026-12-01] capture | hw-power, production: user correction "can solder, not preferred" + HLK-5M05 question
- Tag: `capture`, `hw-power`, `production`. Source: user chat 2026-12-01, relayed by the orchestrator (not in raw): "One correction. I can do soldering. Just not preferred, but it is possible." Corrects the 2026-11-28 statement "user cannot solder". Plus user question on Hestore 100.449.95 = Hi-Link HLK-5M05 (shop page external, datasheet not read) and the orchestrator's answer.
- Updated: concepts/node-power-supply (User constraints: old statement struck + correction; Options §1 J1-21 note; §2 row A′: solder no longer a hard exclusion, "copies / certification doubtful" stays, inferred enclosure / fuse / separation needs; §5.3 excluded list -> "not preferred (solder)"; new Decisions subsection "Soldering correction and HLK-5M05 question"; H4 marked done (W6.15 present, re-labels done, orchestrator-verified + local inspection)), entities/yd-esp32-s3-coreboard (Power path consequence annotated; module stays on 3V3 per OS4), concepts/firmware-architecture (two "user cannot solder" remarks annotated, OS4 unchanged), concepts/productization (D "No soldering": now a preference; 027 req 1 text in tasks/ not edited, change needs architect + user).
- Not changed: earlier log entries mentioning "cannot solder" (append-only history). Decisions H1–H4, D-P1..D-P5, OS4 unchanged. Conflicts: none between sources; user statement superseded by the user, recorded with history. index.md: three summaries. RESUME.md: hw-power section only (production section has no soldering statement, unchanged). Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`. Not committed.

## [2026-12-05] sync | production: status check, commits through eab11d3 pushed
- Tag: `sync`, `production`. Source: orchestrator *local inspection* via git, 2026-12-05 (not in raw): `main` == `origin/main` at `eab11d3`; `4260437`, `2f32d97`, `a2c6dba`, `11373ec`, `eab11d3` committed and pushed. Wiki-keeper *local inspection*: `docs/hardware/measurement-worksheet.md` has every value / photo cell empty; W6.11, W6.13, W6.14, W6.15 are labelled "Required if the supply uses a wall box".
- Updated: concepts/productization (Status: 2026-12-05 bullet; "Not committed yet" in D-P3 and "not committed" in the Later 2026-12-01 bullet struck through, not deleted; `updated` 2026-12-05); index.md (productization summary: D-P3 rows committed and pushed, head `eab11d3`). RESUME.md production section only (Last step, Status, Next, start prompt).
- No raw changes, no new sources. Conflicts: none new. Gates unchanged (023 / 024 wait for 021b acceptance + merge; 026-final / 027 wait for the filled worksheet). Nothing flashed.

## [2026-12-05] capture | production: case V3.0 (DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf + .f3d)
- Tag: `capture`, `production`. Raw (added by the user 2026-12-05): `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.3mf`, `DaikinThermostatMatterModbusRTUBridgeCase_V3.0.f3d`. Method: `datasheet-reader` report 2026-12-05 (3MF mesh analysis with stdlib scripts, renders viewed as images); bounding boxes re-computed independently by the orchestrator, thumbnail + one render viewed (consistent). F3D: zstd-compressed zip entries (method 93), unreadable with installed tools; no parameters extracted. User answers 2026-12-05 (AskUserQuestion, relayed by the orchestrator, not in raw): V3.0 = current design ("state of the art case for now"); 15 x 15 hole = USB-C COM entry; 51 x 11 top slot = wire entry; card slot holds a carrier plate with the YD board + MAX485-M; missing 027 features planned for the next version.
- Created: sources/case-v3-0-fusion. Updated: concepts/productization (front matter sources; E: case V3.0 bullet + 027 comparison table; PD7 note; Risks / open items; Status 2026-12-05 later), entities/yd-esp32-s3-coreboard and entities/max485 (one "fit TBD, W1 / W2" line each; sources + updated), index.md (new source line; productization summary).
- Conflicts: none between sources. Recorded open tension: PD7 / spec 027 (OpenSCAD deliverables) vs the user's Fusion 360 design; not resolved (architect + user). Snap fit is allowed by 027 R9 but differs from the E3 recommendation (two screws).
- Open questions: PD7 vs Fusion / 027 amendment; carrier plate design + material; antenna orientation; wall fixing + wall face; print material; snap vs screws; fit vs W1 / W2; Fusion parameter / STEP export.
- RESUME.md: production section only. Not changed: `raw/`, `firmware/`, `tasks/`, `docs/`, `enclosure/`. Not committed.

## [2026-12-05] sync | production: f6f7554 pushed
- Tag: `sync`, `production`. Orchestrator verified via git (local inspection, not in raw): `f6f7554` (status sync + case V3.0 capture + RESUME.md) is on `main` and pushed (`main` == `origin/main`). Updated: concepts/productization (Status 2026-12-05 later bullet), RESUME.md production section only.

## [2026-12-05] capture | production: user decision D-P6 (early gate for 023 / 024 Part B)
- Tag: `capture`, `production`. Source: user chat 2026-12-05, relayed by the orchestrator (not in raw): "You can proceed and open the gate early as these steps should not be affected by the firmware on site testing. ... please develop these parts to get ready with these as soon as possible."; orchestrator's reply (host-side parts only) accepted by the user by proceeding. Orchestrator *local inspection* 2026-12-05, re-checked by the wiki-keeper: `production/` holds only `RELEASE-NOTES.template.md`; `qrencode` not installed; ESP-IDF v6.0.2 with `nvs_partition_gen.py` present; no "Amendment 2026-12-05" in tasks/023 or tasks/024 yet (architect in progress).
- Updated: concepts/productization (new section "Decision D-P6"; Gates: spec-gate, P1, P2 and unit-001 lines annotated, nothing struck; Status: 2026-12-05 D-P6 bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next (b) + user action qrencode, start prompt).
- Decision: 023 Part B (`production/flash.sh`) and 024 Part B (`dmt_mfg.py` + tests, `provision.sh`, `.gitignore`, `devices.csv`, label template, bench test plan, README steps) open now (`product-dev`). 023 Part A / 024 Part A (`firmware/`), unit 001 provisioning (PD12), flashing and on-device checks stay gated on 021b acceptance + merge + tag `v1.0.0`. Consequences: fctry key schema from local esp_matter / CHIP sources, to be confirmed by Part A (firmware-reviewer); 023 Part B tested with synthetic fixtures, acceptance step 7 deferred.
- Conflicts: none between sources. D-P6 amends the 2026-11-30 spec gates (recorded as an amendment, original wording kept). Not changed: `raw/`, `firmware/`, `tasks/`, `production/`. Not committed.

## [2026-12-05] capture | production: user decisions D-P7 (no AB-OFF prompt in flash.sh) and D-P8 (label fw field X.Y.Z); 023 Part B state
- Tag: `capture`, `production`. Source: user AskUserQuestion answer 2026-12-05, relayed by the orchestrator (not in raw). Question: should `flash.sh` require the AB-OFF confirmation to be typed at a real terminal? Answer (verbatim): "I want the flashing to be as simple as possible. A/B disconnected can be threated as default. Don't need to be checked at flashing". Label fw field: user decision 2026-12-05 = release number only (X.Y.Z). State: orchestrator-verified session reports (not in raw); wiki-keeper *local inspection* 2026-12-05 of `production/` and tasks/023 / 024.
- Decision D-P7: `flash.sh` asks for / checks no AB-OFF confirmation; prints a one-line reminder only (orchestrator choice). Hard rule "flash only with A/B disconnected" unchanged (RESUME hard rules, docs). Residual risk accepted by the user: MAX485-M driver enabled in download mode on a wired bus (OS2; inferred). D-P8: label firmware field = `X.Y.Z`.
- Updated: concepts/productization (plan A `flash.sh` AB-OFF clause struck, not deleted, pointer to D-P7; new section "Decisions D-P7 / D-P8"; D-P6 spec-amendment bullet: amendments now present (uncommitted); Gates: flashing line annotated; Risks: accepted residual risk; Status: 2026-12-05 later bullet with 023 Part B written, build-verifier PASS (shellcheck not run), firmware-reviewer approve after should-fixes + list of applied fixes, AB-OFF removal and spec 023 "Amendment 2026-12-05 (2)" (incl. SHA256SUMS last in A4) in progress, 024 Part B in progress). index.md: productization summary. RESUME.md: production section only.
- Conflicts: D-P7 supersedes plan A and the current spec 023 `AB-OFF` gate wording (lines in Part B and acceptance; architect amending); recorded as a superseding user decision, not a source conflict. Not changed: `raw/`, `firmware/`, `tasks/`, `production/`, RESUME hard rules. Not committed.

## [2026-12-05] capture | production: 023 Part B and 024 Part B done (uncommitted)
- Tag: `capture`, `production`. Source: session facts relayed by the orchestrator, verified by its own re-runs 2026-12-05 (not in raw): product-dev deliverables, build-verifier report (all checks PASS), firmware-reviewer final (approve after should-fixes, no blocker; S1, S2, N1, N2, N5-N9, verifier Q1 / Q2 applied and re-verified). Wiki-keeper *local inspection* 2026-12-05: `production/` file list, `.gitignore` = `devices/`, `__pycache__/`, `devices.csv` header only, amendments present in tasks/023, AB-OFF struck in tasks/024 (line 252).
- Updated: concepts/productization (B: new "fctry key schema (024 Part B)" bullet, derived from local CHIP sources, *external*, to be confirmed by 024 A0.2c; D-P6 consequence pointer; D-P7: tasks/023 Amendment (2) written; Gates: P1 / P2 lines annotated Part B done; Risks / open items: new "Open for Part A" list; Status: two in-progress lines of the earlier 2026-12-05 bullet struck, new 2026-12-05 bullet with flash.sh behaviour, 024 Part B refusals, verification, not-done items, user actions, next), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next (b), start prompt); lines before "## Production track" byte-identical to HEAD.
- Conflicts: none between sources. Recorded wording issue (not a source conflict): spec 024 Goal says fctry holds "passcode and discriminator", the derived schema holds the SPAKE2+ verifier (passcode never on the node); architect to fix.
- Open: Part A A0.2c schema confirmation + Kconfig settings + PrintOnboardingCodes output; SHA256SUMS regeneration after RELEASE-NOTES edits (decision pending); QR quiet zone 1.2 mm (027 label size); real qrencode output (024 T0.2); shellcheck not run; N3 / N4 not applied (optional). User actions: `sudo apt install qrencode`, optionally shellcheck.
- Not changed: `raw/`, `firmware/`, `tasks/`, `production/`, `docs/`, RESUME hard rules. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 023 B / 024 B committed (9600219), qrencode installed
- Tag: `sync`, `production`. Source: orchestrator-verified facts 2026-12-05 (*local inspection*, not in raw): commit `9600219` on main and pushed (main == origin/main); qrencode 4.1.1 installed by the user; unit tests 23 run, OK, 0 skipped; scratch provisioning (serial 001, synthetic fixture release, scratch copy only, real `production/devices/` not written) produced `qr.svg` and a well-formed `label.svg`.
- Updated: concepts/productization (D-P6 inspection / amendment lines, D-P7 amendment line, Gates P1 / P2, Status 023 B / 024 B bullets: "uncommitted" struck with `9600219`; qrencode user action struck; Risks / open items: new label-SVG duplicate-id follow-up; Status: new 2026-12-05 commit + qrencode bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next (b), start prompt); lines before "## Production track" byte-identical to HEAD.
- Finding (follow-up nit for product-dev): `label.svg` has duplicate SVG ids `Pattern` / `QRcode` (qrencode SVG embedded twice, label + card); likely renders fine (inferred), invalid by id; fix by prefixing ids per embed in `embed_svg`. Not phone-scanned; real scan test 024 T1.6.
- Conflicts: none. Not changed: `raw/`, `firmware/`, `production/`, `tasks/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: label.svg duplicate-id fix (uncommitted)
- Tag: `sync`, `production`. Source: orchestrator-verified facts 2026-12-05 (*local inspection*, not in raw): `dmt_mfg.py` `prefix_ids()` gives each embedded qrencode SVG its own id prefix (`qr1-` label, `qr2-` card) and rewrites local refs; `test_dmt_mfg.py` +3 tests (fail on the old code); unit tests 26 run, OK, 0 skipped; scratch provisioning (fixture release, scratch copy only, real `production/devices/` untouched): `label.svg` well-formed, 0 duplicate ids. Not phone-scanned (024 T1.6). Wiki-keeper *local inspection*: `prefix_ids` present, `git diff --stat production/` = 2 files, +63 / -3.
- Updated: concepts/productization (Risks / open items: duplicate-id item struck, "fixed 2026-12-05, uncommitted"; Status: new bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Next (b), start prompt); lines before "## Production track" byte-identical to HEAD.
- Conflicts: none. Not changed: `raw/`, `firmware/`, `production/`, `tasks/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 07e9b51 pushed
- Tag: `sync`, `production`. Source: orchestrator-verified via git 2026-12-05 (*local inspection*, not in raw): commit `07e9b51` "Prefix embedded QR SVG ids per label embed to avoid duplicate ids" is on `main` and pushed (`main` == `origin/main`); contains the label duplicate-id fix (`dmt_mfg.py`, `test_dmt_mfg.py`) and its wiki / RESUME record. Wiki-keeper *local inspection*: HEAD = `07e9b51`.
- Updated: concepts/productization ("uncommitted" struck for the fix in Risks / open items and Status), index.md (productization summary). RESUME.md: production section only (Last step, Status, Next (b), Next (g) suggested next step, start prompt); lines before "## Production track" byte-identical to HEAD.
- Conflicts: none. Not changed: `raw/`, `firmware/`, `production/`, `tasks/`. Nothing flashed. Not committed.

## [2026-12-05] capture | production: D-P9 cookbook + standing docs-current rule
- Tag: `capture`, `production`. Source: user decisions 2026-12-05 (AskUserQuestion + chat, relayed by the orchestrator, not in raw); verbatim user quotes recorded on the page. Wiki-keeper *local inspection*: `tasks/025` amendment present, uncommitted, heading updated during this step from "(DRAFT, awaiting user approval)" to "(approved by the user 2026-12-05)"; root `CLAUDE.md` "User docs must stay current" present, uncommitted; `docs/cookbook.md` absent.
- Updated: concepts/productization (F docs table: cookbook row + note; new section "Decision D-P9 cookbook + standing docs rule"; Status: new 2026-12-05 D-P9 bullet), index.md (productization summary). RESUME.md: one user-approved all-tracks line added under the "Three tracks" paragraph (the only change before "## Production track", verified by diff); production section: Last step, Previous step, Status, Next (h) added as suggested next step, start prompt (D-P9 + standing rule).
- Conflicts: none.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `CLAUDE.md`, `.claude/agents/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: D-P9 cookbook written, standing rule applied (uncommitted)
- Tag: `sync`, `production`. Source: orchestrator-verified facts 2026-12-05 (*local inspection*, not in raw): `docs/cookbook.md` by `product-dev` (92 lines, sections 0–13 + open items; safety lines 1–7 = installer-guide §1 rules 1–6 and 11 headlines word for word; line 8 orchestrator-fixed D-P7 wording; commands match `flash.sh` / provision CLI; pending tags v1.0.1 steps 3 / 11, v1.1.0 steps 5–7; TBD hw-power / 027 / 023 A; links resolve); cookbook link in the four guides; Q3 fixes in `flashing.md` / `commissioning.md`; root `README.md` "Start here"; standing rule in root `CLAUDE.md` and `.claude/agents/product-dev.md` (old A/B-refuse rule replaced per D-P7, never-erase-unless-`--first` kept); `tasks/025` amendment final. Wiki-keeper *local inspection*: cookbook 92 lines, five pending tags, one cookbook link per guide + README, `commissioning.md` console line present, `product-dev.md` lines 19 / 21.
- Updated: concepts/productization (D-P9: written details, Recorded-in / Supersedes lines marked applied; Status: previous Next struck, new bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next (h) done -> awaiting the user's commit go, start prompt); lines before "## Production track" unchanged (verified by checksum).
- Conflicts: none.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `CLAUDE.md`, `.claude/agents/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: c4b9003 pushed
- Tag: `sync`, `production`. Source: orchestrator-verified via git 2026-12-05 (not in raw): `c4b9003` "Add start-to-finish cookbook and keep user docs current (D-P9)" on `main`, pushed (`main` == `origin/main`); contains `docs/cookbook.md`, guide / README changes, root `CLAUDE.md` + `product-dev.md` rule, `tasks/025` amendment, wiki and `RESUME.md`. Wiki-keeper *local inspection*: `git rev-parse origin/main` = `c4b9003`.
- Updated: concepts/productization ("uncommitted" struck for the D-P9 cookbook / amendment / rule; new Status bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status head `c4b9003`, Next (h) + (g), start prompt; commit-go wait removed; suggested next: architect proposal on the Fusion case vs PD7); lines before "## Production track" unchanged (verified with cmp against HEAD).
- Conflicts: none.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `CLAUDE.md`, `.claude/agents/`. Nothing flashed. Not committed.

## [2026-12-05] capture | production: case decisions D-P10–D-P13 (Fusion replaces OpenSCAD)
- Tag: `capture`, `production`. Source: user decisions 2026-12-05 (AskUserQuestion, relayed by the orchestrator, not in raw); spec `tasks/027-enclosure.md` "Amendment 2026-12-05: user's Fusion case V3.0" (architect; approved by the user as relayed; wiki-keeper *local inspection*: header still reads "DRAFT, awaiting user approval", architect finalizing; file uncommitted). D-P10 Fusion 360 replaces OpenSCAD (PD7 amended; .scad / params / stl dropped; agents check exports + keep docs current); D-P11 releases in `enclosure/v<X.Y>/` with original file names (3MF required, F3D, STEP optional, README per version; raw keeps V3.0; later versions straight to enclosure/); D-P12 keep the snap-fit lid (screws only if the fit test shows it loosens); D-P13 carrier plate designed by the user in Fusion (needs W1 / W2). 027 done stays gated on the filled worksheet (D-P5); V3.0 = fit-test prototype. Architect mesh inferences recorded as *(inferred)*: antenna end probably at the floor, wall-face choice, A/B terminal fixed in the Box, 024 label 25 x 25 mm (template, *local inspection*).
- Updated: concepts/productization (A folder line struck + pointer; E: OpenSCAD line struck, "Open" PD7 note resolved, R9 row D-P12; PD7 struck + D-P10 pointer; new section "Decisions D-P10–D-P13 case"; V3.0 open-questions line in Risks updated; Gates unchanged; Status bullet), sources/case-v3-0-fusion (Open questions: PD7, snap vs screws, carrier designer answered; antenna, wall fixing / face, material, W1 / W2 fit kept open with the architect inferences marked inferred), index.md (both summaries). RESUME.md: production section only (Last step, Previous step, Status, Next, start prompt); lines before "## Production track" unchanged (cmp against HEAD).
- Conflicts: none between sources. Recorded: the 027 amendment header still says DRAFT while the user approval is relayed (in progress, not a conflict).
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `enclosure/` (does not exist), `CLAUDE.md`, `.claude/agents/`. Nothing printed or flashed. Not committed.

## [2026-12-05] sync | production: 027 A8 done (enclosure/v3.0 copy, mesh check, docs)
- Tag: `sync`, `production`. Source: orchestrator-verified facts 2026-12-05 (*local inspection*, not in raw; uncommitted): `tasks/027` amendment header final ("(approved by the user 2026-12-05)", A8 "May start now" + Answers subsections); 027 A8 by `product-dev`: `enclosure/v3.0/` byte-identical copies of both raw case files (`cmp` OK; SHA-256 3MF `537a6118…e5fe5`, F3D `68bec662…82787`), `enclosure/README.md`, `enclosure/v3.0/README.md`, `enclosure/v3.0/checks.txt`, `enclosure/tools/mesh_check.py` + `test_mesh_check.py` (6 OK); mesh check matches the wiki; check report: pass C01–C17 + C40 / C41, cannot check R1 / R2 / R7 COM vs plug / strain-relief sizing / RSSI / material / snap fit, fail R4, R5, R6, R7 A/B terminal, R7 strain relief, wall fixing; docs: cookbook step 4 item 3 + open-items line, BOM enclosure checklist line, 5.1 Case row, new Carrier plate row. Wiki-keeper *local inspection*: `sha256sum` of both copies = the stated hashes; `test_mesh_check.py` re-run 6 OK; `tasks/027` line 138 header final; `checks.txt` read (C01–C42).
- Updated: concepts/productization (E: new "V3.0 in the repo" bullet with check report + docs; D-P10–D-P13: DRAFT-header note struck (header final), "enclosure/ does not exist" struck, "May start now" marked done; Status: previous Next struck, new 027 A8 bullet), sources/case-v3-0-fusion (new section "Repo copy and check report"), index.md (both summaries). RESUME.md: production section only (Last step, Previous step, Status, Next, start prompt); lines before "## Production track" byte-identical to HEAD (cmp).
- Conflicts: none (tool mesh results equal the source page).
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `enclosure/`, `CLAUDE.md`, `.claude/agents/`. Nothing printed or flashed. Not committed.

## [2026-12-05] sync | production: 75f8358 pushed
- Tag: `sync`, `production`. Source: orchestrator-verified via git 2026-12-05 (*local inspection*, not in raw): commit `75f8358` "Add enclosure V3.0 prototype copy, mesh check and 027 amendment" is on main and pushed (main == origin/main); it contains `enclosure/` (v3.0 copies, READMEs, `checks.txt`, `tools/mesh_check.py` + test), the final `tasks/027` amendment, `docs/cookbook.md` + `docs/hardware/BOM.md` edits, wiki and `RESUME.md`.
- Updated: concepts/productization ("uncommitted" for the 027 A8 / 027 amendment work struck in E "V3.0 in the repo", the 027 spec line, the "May start now" done item and both Status bullets; "commit go pending" struck), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next item (g), start prompt).
- Conflicts: none.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `enclosure/`, sources/case-v3-0-fusion (its section heading still says "uncommitted"; left for the caller). Nothing printed or flashed. Not committed.

## [2026-12-05] sync | production: cookbook newcomer pass 01f16ce + D-P14 guides
- Tag: `sync`, `production`. Source: user direction + decisions 2026-12-05 (chat + AskUserQuestion, relayed by the orchestrator, not in raw); *local inspection* via git / filesystem 2026-12-05: `01f16ce` (cookbook only, +29 / -8, 113 lines) on main, `main` == `origin/main`; `tasks/028-guides-human-agent.md` untracked, header still "DRAFT, awaiting user approval" (orchestrator: approved, architect finalizing); `AGENTS.md`, `docs/build-from-source.md`, `.claude/skills/new-node/` do not exist.
- Updated: concepts/productization (F docs table: cookbook audience, new rows build-from-source and AGENTS.md + skill; new section "Decision D-P14 guides for humans and agents" with the verbatim user direction, Q1–Q4, acceptance, open items; Status bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next item 0, start prompt); lines before "## Production track" unchanged (cmp vs HEAD).
- Conflicts: spec header (DRAFT) vs relayed approval: recorded as a timing note, not a conflict of content.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `CLAUDE.md`, `.claude/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 028 implemented, reviews, D-P15 / D-P16
- Tag: `sync`, `production`. Source: session facts relayed by the orchestrator 2026-12-05 (not in raw): 028 implemented by `product-dev` (uncommitted: `docs/build-from-source.md`, `AGENTS.md`, `.claude/skills/new-node/SKILL.md`, cookbook link line + "job." fix, `CLAUDE.md` W5, `orchestrator.md` W6, `product-dev.md` W7; orchestrator fact check OK except the orchestrator line's write scope); firmware-reviewer (never-list + G3) approve after should-fixes, G3 question self-contradictory, coverage gaps (RST, re-flash, `--update`, RO fallback, console) and never-list gaps; desk walk-through (`build-verifier`, read-only, no board) PASS (stopped at step 3, nothing flashed, no secret opened), G3 coverage FAIL, broken link installer-guide -> `docs/production/install-checklist.md`; user decisions D-P15 (Q-FLASH / Q-CONNECT replace G3, one yes per action) and D-P16 (orchestrator [A] scope, no sudo / other writes / push). Wiki-keeper *local inspection*: new files exist (untracked); `tasks/028` header "APPROVED 2026-12-05", amendment "(2)" not yet in the file; `docs/installer-guide.md` modified in the working tree (link replaced by `TBD (022)`; HEAD lines 87 / 100 had the path).
- Updated: concepts/productization (D-P14: spec-header note struck + updated, Q3 / G3 wording struck and marked superseded, "Not yet done" struck, new bullets 028 implemented / reviewer / desk walk-through; new section "Decisions D-P15 / D-P16"; Status: previous Next struck, new bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next item 00, start prompt); lines before "## Production track" byte-identical to HEAD (cmp).
- Conflicts: G3 question (D-P14 Q3) vs the actions it guards (flash needs USB; BOOT / reset need a running node), found by firmware-reviewer; resolved by the user in D-P15; old wording kept struck.
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `CLAUDE.md`, `.claude/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 028 fix rounds 1 + 2, desk-accepted, reviewer APPROVE
- Tag: `sync`, `production`. Source: session facts relayed by the orchestrator 2026-12-05 (not in raw; uncommitted): fix round 1 (`AGENTS.md` Q-FLASH / Q-CONNECT verbatim, full coverage incl. `--update` / retries / RO fallback, BOOT / RST, factory reset, console; never-list; dirty-tree ask; next-free serial; step 9 gates; explicit `git add`; `SKILL.md` safety sentence; orchestrator line = D-P16 [A] list; cookbook status line; installer-guide `TBD (022)`); second desk walk-through (`build-verifier`, no board: stop at step 3, no flash, no secret, links resolve); fix round 2 (BOOT / RST wording, ttyACM0-absent rule, cookbook 13 item 2); "linked guides lack Q-FLASH" judged out of scope; `tasks/028` amendment "(2)" aligned (architect); firmware-reviewer final APPROVE + two minors applied. Acceptance 1–6 met, 7 (bench, unit 001, v1.1.0) pending. Wiki-keeper *local inspection*: `AGENTS.md` lines 11 / 12 carry both questions verbatim, BOOT / RST sentence present, ttyACM0 rule in step 2, "repeat step 7" at line 35; cookbook line 5 status line; installer-guide lines 87 / 100 `TBD (022)`; `tasks/028` line 133 "Amendment 2026-12-05 (2)".
- Updated: concepts/productization (D-P14: new bullet "Implemented and accepted at the desk"; D-P15 / D-P16: "In progress" struck, new bullet "Implemented" with fix rounds, walk-through, amendment, reviewer, local inspection, acceptance, open; Status: previous Next struck, new bullet), index.md (productization summary). RESUME.md: production section only (Last step, Previous step, Status, Next item 00 = commit go for 028, start prompt with entry points AGENTS.md + skill new-node / docs/cookbook.md + docs/build-from-source.md); lines before "## Production track" byte-identical to HEAD (cmp).
- Conflicts: none new. Recorded as a judgement, not a conflict: walk-through point "linked guides lack Q-FLASH" vs orchestrator scope decision (out of scope).
- Not changed: `raw/`, `firmware/`, `production/`, `docs/`, `tasks/`, `AGENTS.md`, `CLAUDE.md`, `.claude/`. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 264d834 pushed
- Tag: `sync`, `production`. Source: orchestrator-verified via git 2026-12-05 (not in raw): commit `264d834` "Add agent and human new-node guides with Q-FLASH/Q-CONNECT (028)" is on `main` and pushed (`main` == `origin/main`); it contains `AGENTS.md`, `.claude/skills/new-node/SKILL.md`, `docs/build-from-source.md`, `docs/cookbook.md`, `docs/installer-guide.md`, `CLAUDE.md`, `.claude/agents/orchestrator.md` + `product-dev.md`, `tasks/028`, wiki and `RESUME.md`.
- Updated: concepts/productization (028 "uncommitted" struck -> committed and pushed in `264d834` in the D-P14 / D-P15 / D-P16 sections and the two Status bullets; "Next: commit go" struck, Next = bench walk-through on unit 001 at v1.1.0), index.md (productization summary). RESUME.md: production section only (Last step / Status / Next / start prompt; "commit go" removed); lines before "## Production track" byte-identical to HEAD (cmp).
- Conflicts: none. Not changed: `raw/`, `firmware/`, code. Nothing flashed. Not committed.

## [2026-12-05] sync | production: HTTPS clone URL, repo public
- Tag: `sync`, `production`. Source: user chat 2026-12-05 relayed by the orchestrator (not in raw): "the repo is public, add the HTTPS URL". Recorded as a user statement: the repo is public.
- Consequence (*local inspection*, uncommitted): `docs/cookbook.md` section 2 item 2 gives `git clone https://github.com/petertoth5/DaikinFancoilMatterThermostat.git` first, SSH form as the alternative (`git diff --stat`: 1 line). `tasks/028` open item "HTTPS clone URL TBD (user)" is closed by the architect (*local inspection*: `tasks/028` line 129 struck + "Closed 2026-12-05", line 169 edited; uncommitted).
- Updated: concepts/productization (HTTPS-URL open item struck in the D-P14 and D-P15 / D-P16 sections and in the two 2026-12-05 Status bullets; new Status bullet), index.md (productization summary). RESUME.md: production section only (Last step / Status / Next / start prompt); lines before "## Production track" byte-identical to HEAD (cmp).
- Conflicts: none. Not changed: `raw/`, `firmware/`, code. Nothing flashed. Not committed.

## [2026-12-05] sync | production: 3388bea pushed
- Source: orchestrator-verified via git 2026-12-05 (not in raw): commit `3388bea` "Add public HTTPS clone URL to cookbook and close 028 open item" is on main and pushed (main == origin/main; head `3388bea`).
- Updated: concepts/productization (HTTPS clone URL Status bullet: "uncommitted" struck, committed and pushed in `3388bea`; Next unchanged), index.md (productization summary: HTTPS URL "uncommitted" struck). RESUME.md: production section only (Last step / Previous step / Status / Next 00 / start prompt; head `3388bea`); lines before "## Production track" byte-identical to HEAD (cmp).
- Next unchanged: bench walk-through on unit 001 at v1.1.0 (028 acceptance 7); 021b on-site acceptance -> 023 A / 024 A; worksheet W1 / W2; next case version.
- Conflicts: none. Not changed: `raw/`, `firmware/`, code. Nothing flashed. Not committed.

## [2026-12-05] sync | production, hw-power: session hand-off
- Source: orchestrator-verified via git 2026-12-05 (not in raw): head `89f5879`, main == origin/main; working tree clean except four untracked `Knowledgebase/raw/*:Zone.Identifier` files (Windows download metadata; user decides delete / git-ignore). hw-power 2026-12-01 edits are committed in `11373ec` (wiki, RESUME) and `eab11d3` (worksheet W6.15 + re-labels, tasks/026 amendment 2), both pushed.
- Updated: sources/case-v3-0-fusion ("Repo copy and check report" heading: "uncommitted" struck, committed in `75f8358`). RESUME.md: production section rewritten as a short hand-off (last step = session closed, open points 1-8, new start prompt with entry points, D-P1..D-P16, docs-current rule, gates, hard rules); hw-power section: only the three stale commit-status words fixed (`11373ec` / `eab11d3`). SW sections and the top "Docs current" line unchanged.
- Left as is (not 2026-12-05 production work): concepts/node-power-supply line ~200 "uncommitted" (hw-power 2026-12-01, now in `11373ec` / `eab11d3`); older SW-track "uncommitted" notes in concepts/firmware-architecture and concepts/firmware-history.
- Conflicts: none. Not changed: `raw/`, `firmware/`, code. Nothing flashed. Not committed.
