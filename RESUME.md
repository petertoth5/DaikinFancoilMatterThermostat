# RESUME

Update after EVERY step. Keep short.

## Project
Matter-over-Wi-Fi thermostat on ESP32-S3-WROOM-1-N16R8-M + MAX485-M breakout (bench + on-site phase-1 run; MAX3485 3.3 V module for deployment, D23 amended), connected to the Daikin EKWHCTRL1 **"A A B B -" Modbus RTU port** (nothing else there). Node = **sole Modbus master** (FC03 polling; FC06 on Matter commands in phase 3). Phasing: 1 on-site read probe -> 2 Matter read-only mirror -> 3 Matter writes; **amended (OS6, W1–W14):** console-only writes in a separately built phase-1 **write image** (task 019) for an on-site control test; read image and Matter image stay write-free until phase 3. Knowledge: `Knowledgebase/wiki/` (agent-maintained, start at `index.md`; design and decisions in `concepts/firmware-architecture.md`), sources `Knowledgebase/raw/` (read-only for agents). Rules: root `CLAUDE.md`. Agents: `.claude/agents/README.md`. Tasks: `tasks/README.md`, spec `tasks/019-probe-console-writes.md`.

## Last step (2026-11-28)
- **Phase-1 on-site run COMPLETE 2026-11-28** (C, D.1-D.11, B.W, E to E.5). Full record: wiki `concepts/firmware-architecture.md` s7 (on-site entries, "On-site after E", "Phase-1 exit status 2026-11-28" table for items 1-11), s8; captures `docs/phase1-probe/site-2026-11-28.log`, `-d.log` (read image), `-w.log` (write image, `fw=f5f78f5-dirty`).
- Key results: address 01; crossed polarity; every register OK or exc 02; FC03 qty > 1 OK on supported ranges; `dur_ms` 120-132; read soak 3933 txns 0.1 % (no >= 60 min snapshot); FC06 accepted on 231 / 201; E.4 / E.6 untested; D.9 panel normal, 105 bit 0 / 104 bit 12 = 0; **D.9x: +77 `gap_bytes` with polling off = bursts not caused by our polling** (source open, PR13 / 021b verify-after-settle); D.10 `mb silence 60` ok; D.11 node disconnected, panel normal.
- **Conflicts recorded (not resolved):** (1) user: `fan max` did not land vs capture: a second arm + `fan auto` (`PRE 201 OK 0003`, `W 860722 DONE 201 0003 -> 0000`) precedes the `mb regs` showing `0x0000`; (2) D.9 pause: user > 300 s vs capture ≈ 137 s; (3) relay "103 OK lines" vs 217 in `site-2026-11-28.log`.
- Deviations recorded: flash and B.W with A/B connected, E.0 at 8.7 min (stats <= 5.2 min apart), E before D.9/D.10, E ended at E.5 (re-arm used for `fan auto`, not restore), log off during E/D.9/D.10, D.8 snapshots, 20 kOhm pull-up removed, node GND unconnected.
- **New draft for the user:** `docs/phase1-probe/measurement-log-2026-11-28.md` (filled template incl. bench B of 2026-11-27; open points listed at its end). Not in raw yet.

## Status / gates
- **Task 019 accepted on hardware 2026-11-28** (B.W passed on site, deviations recorded). Control test E done to E.5 and ended by the user (E.4 / E.6 later with 021b). **Phase-1 on-site run complete 2026-11-28; node disconnected from the panel.**
- Expected write-image header (for the later B.W run; after `mb log on`; with the console-race fix it should also appear at boot, B.W.1 confirms): `# dmt-probe v1 addr=1 baud=9600 fw=<git short hash of HEAD at build time> writes=console`. The `fw=` value follows git HEAD at build time and changes with every commit; record whatever is printed (`BW.fw`).
- Phase 1 done; bench section B done 2026-11-27 (R7 caveat). Phase 2a code done (015 `9dbace6`, 016 `03dacf5`, 017 `6b10c93`); open on device: D6 factory reset + 017 D5, D7 Apple Home, O7 + D4 IM status (chip-tool), O9 idle 2 min, NVS free space.
- Spec 018 (2b-A) to be revised into task 020 (PR14); 2b-B folded into 020, 2b-C deferred (PR12). Specs 020/021a wait for the site logs in `raw/` + `/capture`; 021b for the captured E results; 022 can be written now.
- Dev env: ESP-IDF v6.0.2 (`. ~/esp/esp-idf-v6.0.2/export.sh`); USB via usbipd-win -> `/dev/ttyACM0` (wiki `concepts/dev-environment.md`).
- Tooling note: subagents' read-only Bash calls are sometimes blocked after the RTK hook rewrite; fall back to the Read tool.
- Working mode S1–S5: wiki once per task at acceptance; full `firmware-reviewer` only for bus-touching code; fewer, bigger tasks; orchestrator batches questions once per task.

## Hard rules for bench and site (OS1–OS6 + checklist A)
- Never touch "+ A B -" or CP. Connect/disconnect A/B only with the node unpowered and mains off. No flashing, BOOT or held RST with A/B wired; on-site flashing allowed only with A/B disconnected, node unplugged + mains off for (dis)connecting (W4 amended 2026-11-28).
- OS1 site run with the current MAX485-M (MAX3485 = deployment). OS2 D8 unchanged (single 10k DE pull-down), ~0.3 s boot-window driver-enable risk accepted. OS3 boot latch: `activity` 1–7 -> USB power-cycle, max 2 retries; ≥ 8 or 3rd latch -> abort. OS4 RO direct to GPIO4 + 20k pull-up (amended 2026-11-28: 20k removed on site, user-accepted), module VCC 3.3 V, never 5 V. OS5 never run an image without the early DE hold (the 2a Matter image) with A/B wired; after the site run disconnect A/B first, then re-flash Matter. OS6 control test (checklist E) only after D.10, armed only from E.2, gate E.0.
- STOP rules: checklist B.16/B.W/E (BADFRAME or `gap_bytes` > 0 -> stop, architect; B.W.7 stack < 1024 B -> stop).

## Next
1. **User:** review `docs/phase1-probe/measurement-log-2026-11-28.md`, answer its "Open points" (fan max second arm / button press, D.9 duration, D.9x confirmation, D.11 "+ A B -" + photo, C.1 file names, B.W.4/B.W.5), then copy it into `Knowledgebase/raw/` (the three site captures already appeared there on 2026-11-28 as `phase1-probe-2026-11-28-{a-bench-c,b-read-image,c-write-image}.log`, not yet ingested; `bench-2026-11-27.log` not in raw) -> `wiki-keeper` `/capture`.
2. Before any Matter re-flash: A/B stay disconnected (OS5); Matter re-flash pending.
3. `architect`: spec 022 now; 020 + 021a after the capture; 021b after E captured (verify-after-settle policy using D.9x, E.4 / E.6 tests).
4. Later: phase-2a leftovers (Status); after-trip decisions: node GND to "-", `G` log line + framing counter, MAX3485 swap; fix checklist C.3 / A.2 CP inconsistency.

## Start prompt (copy/paste into a fresh session in this repo; orchestrator is the default agent, else `claude --agent orchestrator`)
```
Read RESUME.md and CLAUDE.md, then continue the DaikinFancoilMatterThermostat project from "Next". Use the wiki (Knowledgebase/wiki/index.md, design in concepts/firmware-architecture.md) as the source of truth. Decided: D1-D23, 2a-1..10, 2b-P1..P10, OS1-OS6, W1-W14 (W4 amended 2026-11-28), PR1-PR14 (combined 2b+3 plan), spec 019 with A1-A10 and B1-B4. Task 019 accepted on hardware (B.W on site 2026-11-28). The phase-1 on-site run is COMPLETE (2026-11-28): exit status table in wiki firmware-architecture s7 "Phase-1 exit status 2026-11-28"; conflicts recorded there (fan max landed or not; D.9 pause 137 s vs > 300 s). Draft measurement log for the user: docs/phase1-probe/measurement-log-2026-11-28.md. Continue with Next step 1 (user review, then logs into Knowledgebase/raw/ + /capture), then 022 / 020 / 021a specs (021b after E captured). Node is disconnected; Matter re-flash only with A/B disconnected (OS5). Respect the hard rules in RESUME.md. Update RESUME.md after every step.
```
