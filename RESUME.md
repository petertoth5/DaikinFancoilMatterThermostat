# RESUME

Update after EVERY step. Keep short.

## Project
Matter-over-Wi-Fi thermostat on ESP32-S3-WROOM-1-N16R8-M + MAX485-M breakout (bench + on-site phase-1 run; MAX3485 3.3 V module for deployment, D23 amended), connected to the Daikin EKWHCTRL1 **"A A B B -" Modbus RTU port** (nothing else there). Node = **sole Modbus master** (FC03 polling; FC06 on Matter commands in phase 3). Phasing: 1 on-site read probe -> 2 Matter read-only mirror -> 3 Matter writes; **amended (OS6, W1–W14):** console-only writes in a separately built phase-1 **write image** (task 019) for an on-site control test; read image and Matter image stay write-free until phase 3. Knowledge: `Knowledgebase/wiki/` (agent-maintained, start at `index.md`; design and decisions in `concepts/firmware-architecture.md`), sources `Knowledgebase/raw/` (read-only for agents). Rules: root `CLAUDE.md`. Agents: `.claude/agents/README.md`. Tasks: `tasks/README.md`, spec `tasks/019-probe-console-writes.md`.

## Last step (2026-11-28)
- **User decisions recorded in the wiki** (firmware-architecture s6/s7/s8): spec 020 B1-B7 and spec 021a V1-V9 + minor defaults approved as recommended. **V1/V2 amend PR6:** >= 15 s between writes, verify-after-settle (immediate read-back, then +15/+20/+25 s, never resend; reason: capture c lines 672-687, `fan max` ~5.6 s after `fan auto`, line disturbed until ~744.4 s). 021b (R1-R3) and 022 (P13, I1-I5) written, NOT decided.
- Earlier today: all four site files captured (logs a/b/c + measurement log); `fan max` landed (resolved); D.9 137 s vs "5 min" kept as a conflict.

## Status / gates
- **Task 019 accepted on hardware 2026-11-28** (B.W passed on site, deviations recorded). Control test E done to E.5 and ended by the user (E.4 / E.6 later with 021b). **Phase-1 on-site run complete 2026-11-28; node disconnected from the panel.**
- Expected write-image header (for the later B.W run; after `mb log on`; with the console-race fix it should also appear at boot, B.W.1 confirms): `# dmt-probe v1 addr=1 baud=9600 fw=<git short hash of HEAD at build time> writes=console`. The `fw=` value follows git HEAD at build time and changes with every commit; record whatever is printed (`BW.fw`).
- Phase 1 done; bench section B done 2026-11-27 (R7 caveat). Phase 2a code done (015 `9dbace6`, 016 `03dacf5`, 017 `6b10c93`); open on device: D6 factory reset + 017 D5, D7 Apple Home, O7 + D4 IM status (chip-tool), O9 idle 2 min, NVS free space.
- Spec 018 (2b-A) to be revised into task 020 (PR14); 2b-B folded into 020, 2b-C deferred (PR12). **Spec gate (PR14) now OPEN per the wiki:** site logs are in `raw/` and captured, which unblocks 020 + 021a; E is captured in log c, which unblocks 021b (E.4 / E.6 untested, verify-after-settle open). bus-topology items 1, 1b, 4, 5 are answered with console evidence. Item 3 (termination) is answered by the user's C.3 measurement, now in raw (measurement log). Items 1 / 5 also rely on user-reported facts in the same file (C.5 address, crossed wiring). **Specs 020 / 021a / 021b / 022 written; 020 + 021a approved; `firmware-dev` implementing 020 and 021a Part A in parallel.** Open inside item 1: origin of the bytes at operation start (D.9x, PR13). 022 can be written now.
- Dev env: ESP-IDF v6.0.2 (`. ~/esp/esp-idf-v6.0.2/export.sh`); USB via usbipd-win -> `/dev/ttyACM0` (wiki `concepts/dev-environment.md`).
- Tooling note: subagents' read-only Bash calls are sometimes blocked after the RTK hook rewrite; fall back to the Read tool.
- Working mode S1–S5: wiki once per task at acceptance; full `firmware-reviewer` only for bus-touching code; fewer, bigger tasks; orchestrator batches questions once per task.

## Hard rules for bench and site (OS1–OS6 + checklist A)
- Never touch "+ A B -" or CP. Connect/disconnect A/B only with the node unpowered and mains off. No flashing, BOOT or held RST with A/B wired; on-site flashing allowed only with A/B disconnected, node unplugged + mains off for (dis)connecting (W4 amended 2026-11-28).
- OS1 site run with the current MAX485-M (MAX3485 = deployment). OS2 D8 unchanged (single 10k DE pull-down), ~0.3 s boot-window driver-enable risk accepted. OS3 boot latch: `activity` 1–7 -> USB power-cycle, max 2 retries; ≥ 8 or 3rd latch -> abort. OS4 RO direct to GPIO4 + 20k pull-up (amended 2026-11-28: 20k removed on site, user-accepted), module VCC 3.3 V, never 5 V. OS5 never run an image without the early DE hold (the 2a Matter image) with A/B wired; after the site run disconnect A/B first, then re-flash Matter. OS6 control test (checklist E) only after D.10, armed only from E.2, gate E.0.
- STOP rules: checklist B.16/B.W/E (BADFRAME or `gap_bytes` > 0 -> stop, architect; B.W.7 stack < 1024 B -> stop).

## Next
1. `firmware-dev`: finish 020 and 021a Part A (in parallel) -> `build-verifier` + `firmware-reviewer`.
2. **User:** decide 021b R1-R3 and 022 P13, I1-I5; **decide the Matter controller for the site** (Home Assistant is NOT on the fancoil site's network). User wants to test on site today and finish development in this session.
3. 021b -> review -> bench flash -> site install per 022 (re-check D.9 > 300 s with the production image; Matter re-flash only with A/B disconnected, OS5).
4. Later: phase-2a leftovers (Status); node GND to "-", framing counter (deferred, B3), MAX3485 swap; fix checklist C.3 / A.2 CP inconsistency; optional: user corrects the `fan max` relay error in a new raw version of the measurement log.

## Start prompt (copy/paste into a fresh session in this repo; orchestrator is the default agent, else `claude --agent orchestrator`)
```
Read RESUME.md and CLAUDE.md, then continue the DaikinFancoilMatterThermostat project from "Next". Use the wiki (Knowledgebase/wiki/index.md, design in concepts/firmware-architecture.md) as the source of truth. Decided: D1-D23, 2a-1..10, 2b-P1..P10, OS1-OS6, W1-W14 (W4 amended 2026-11-28), PR1-PR14 (combined 2b+3 plan; PR6 amended by 021a V1/V2), spec 019 with A1-A10 and B1-B4, spec 020 B1-B7, spec 021a V1-V9 + minor defaults (2026-11-28). Open decisions: 021b R1-R3, 022 P13/I1-I5, Matter controller on site (HA not on the site network). Task 019 accepted on hardware. The phase-1 on-site run is COMPLETE (2026-11-28): exit table in wiki firmware-architecture s7 "Phase-1 exit status 2026-11-28"; fan max landed (resolved); D.9 pause 137 s vs "5 min" kept as a conflict (item 10 partly answered, > 300 s re-check per 022). All four site files are in raw and captured (wiki sources/phase1-probe-2026-11-28-{a,b,c,measurement-log}); the spec gate for 020/021a/021b is open. Continue with Next: firmware-dev 020 + 021a Part A in parallel (in progress) -> review -> user decisions 021b/022 + site controller -> 021b -> build-verifier + firmware-reviewer -> bench flash -> site install per 022. Node is disconnected; Matter re-flash only with A/B disconnected (OS5). Respect the hard rules in RESUME.md. Update RESUME.md after every step.
```
