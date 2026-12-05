# 028 Guides: human setup/build guide and agent new-node guide

**Status: APPROVED 2026-12-05** (user, AskUserQuestion relayed by the orchestrator; all four questions answered as recommended, see "Decisions"). Proposal by the architect, 2026-12-05. Production track; implementer = `product-dev` (sonnet). Work may start now: the cookbook pass it depends on is committed (`01f16ce`).

User direction 2026-12-05 (verbatim): "Keep all how-to-s up to date. I'd go to a direction where we have a guide for: - Human users to be able to set up the environment and do the firmware compile (if needed)/flashing the latest release of the formware we will deliver as soon as the on-site tests performed. - Agents to set up the whole toolchain and guide the user till setting up a new thermostat node."

Builds on: D-P9 (one cookbook, final flow, `(pending vX.Y.Z)` tags, GitHub markdown, simple), CLAUDE.md "User docs must stay current", D-P7 (`flash.sh` asks nothing about A/B; the hard rule is unchanged), D-P6 (host tools early), tasks 023 (V1: tag `v1.0.0` on the 021b merge, first release folder `v1.0.1`), 024 (`fctry` from `v1.1.0`), 025 + its cookbook amendment.

## Decisions (approved 2026-12-05)
| # | Question | Answer |
|---|---|---|
| Q1 | Human guide | **G1-A**: cookbook (short path, incl. PC setup) + one new `docs/build-from-source.md` for "compile if needed". |
| Q2 | Agent guide | **G2-C + G2-X**: root `AGENTS.md` holds the procedure; thin skill `.claude/skills/new-node/SKILL.md` points to it; one added line in `.claude/agents/orchestrator.md` lets the orchestrator **run** (not only read) this procedure's commands in the main session. |
| Q3 | A/B confirmation | **G3-A**: before every flash, BOOT press and factory reset the agent asks "A/B disconnected, node unplugged, mains off?" and waits for the user's yes. `flash.sh` stays prompt-free (D-P7). |
| Q4 | Ownership, rule, gate | product-dev (sonnet) writes the new files and the user-approved config edits to `CLAUDE.md`, `.claude/agents/orchestrator.md`, `.claude/agents/product-dev.md`; the docs-current rule is extended per G4; work starts now with pending tags; acceptance = desk walk-through by a fresh agent now (no board; stops at the first pending step, flashes nothing) + bench walk-through with the user on unit 001 at `v1.1.0`; firmware-reviewer reads only the never-list and the G3 wording. |

Rejected alternatives (for the record): G1-B (all in cookbook), G1-C (separate `docs/setup.md`); G2-A (AGENTS.md only), G2-B (skill only), G2-Y (separate `node-assistant` agent); G3-B (reminder only, no question).

## Goal
1. A human can go from a bare PC to a flashed, labelled, commissioned node using the docs alone; flashing a delivered release is the default path, building from source is a side path "only if needed".
2. A fresh agent in this repo can set up the toolchain and walk the user to a working new node, running only the steps an agent may run and handing every physical or safety step to the user.
3. Commands live in one place; the agent guide links to them and adds only agent checks.

## G1. Human guide (decided: G1-A)
Facts today: the cookbook has "2. Set up your PC (once)" (Linux / WSL2 + `usbipd-win`, IDF v6.0.2 into `~/esp/esp-idf-v6.0.2`, `./install.sh esp32s3`, `export.sh`, `qrencode`, `/dev/ttyACM0`). Every path needs the IDF env, because `flash.sh` refuses without IDF v6.0.2 active (`production/flash.sh` line 98). `flash.sh` only reads `production/releases/<version>/` (line 7); a release is made by `firmware/matter/tools/make_release.sh` (023 A4, gated).

The cookbook stays the short path; PC setup stays in cookbook section 2. Content of the new `docs/build-from-source.md` (all facts from committed files / wiki; gated steps tagged):
1. **When you need it:** (a) no release folder exists yet (today; first release `v1.0.1`); (b) you are the maintainer making a new release; (c) you develop the firmware. A different board is not a build step: a new board profile is a firmware task (023 A, pin overlay = bus-touching, firmware-reviewer). Otherwise use the cookbook's release path.
2. **What to build from:** a release tag after `v1.0.0` (`git checkout vX.Y.Z`), or `main` for a new release. Never a `wip/*` branch. `(pending v1.0.0)`
3. **Make a release (maintainer):** in `firmware/matter`, IDF env active: `tools/make_release.sh --board yd-esp32-s3-n16r8` (023 A4 usage; clean tree required; it runs `rm -rf build build_ro`, builds W and RO, writes `production/releases/v<ver>/`). Then flash with the cookbook's `flash.sh` step. Command text is copied from the script's `--help` at 023 A acceptance. `(pending v1.0.1)`
4. **Variants:** `w` (`build/`, guard `bus-write`) and `ro` (`build_ro/`, guard `bus`). SIM (`build_sim/`) is a developer overlay: never in a release, `flash.sh` refuses it, and it is **never** run with A/B wired (it does not drive DE; OS5).
5. **Build cost:** clean Matter build about 26 min; with about 7 GB RAM cap the jobs (`firmware/README.md`: `cmake --build build -j2`) (wiki `dev-environment`). Whether `make_release.sh` needs a cap: `TBD (023 A)`.
6. **Developer builds** (`idf.py` per build dir, host tests, `libbsd-dev`): link to `firmware/README.md`, not copied. Developer images go on the bench only, A/B disconnected.

## G2. Agent guide (decided: G2-C + G2-X)
- `AGENTS.md` (repo root) holds the whole procedure, agent-neutral (other tools read AGENTS.md by convention; external, unverified per tool).
- `.claude/skills/new-node/SKILL.md` is a thin wrapper: front matter (`name: new-node`, a `description` that names "set up / provision / flash a new thermostat node") and one body line "Follow `AGENTS.md`, section "New node", exactly; it is the only source of steps." No steps of its own.
- The orchestrator (default main agent, `.claude/settings.json`) runs the procedure itself in the main session (one added line, wording below). No new agent; the user starts `claude` and asks.

**Procedure (AGENTS.md "New node").** Each step: link to the cookbook section that owns the commands, the agent's verification, and a stop point. `[A]` = agent runs it, `[U]` = agent hands it to the user and waits for the user's answer.
1. `[A]` Detect: OS (`uname -r` contains `microsoft` -> WSL2), repo clone and `git status`, `~/esp/esp-idf-v6.0.2` present, `qrencode` present, `/dev/ttyACM*` present. Report a short table.
2. Install / verify tools (cookbook 2):
   - `[A]` IDF clone + `./install.sh esp32s3` (no sudo; ask before the multi-GB download). Verify: `. ~/esp/esp-idf-v6.0.2/export.sh && idf.py --version` reports v6.0.2.
   - `[U]` anything with `sudo` (`apt install qrencode`, Espressif prerequisites): the agent prints the command, the user runs it. Verify `[A]`: `qrencode --version`.
   - `[U]` WSL2: `usbipd-win` install and `usbipd attach` run on Windows. Verify `[A]`: `ls /dev/ttyACM0`.
3. `[A]` Get the release (cookbook 3): `git pull`; newest `production/releases/vX.Y.Z/`; `sha256sum -c SHA256SUMS` in it. No release: stop and offer `docs/build-from-source.md` (maintainer only). `(pending v1.0.1)`
4. `[U]` Build the node (cookbook 4): wiring, case, power. The agent only asks "done, A/B to the panel not connected?".
5. `[A]` Provision (cookbook 5): ask the user for the serial (agent proposes the next free one from `devices.csv`), run `provision.sh`. Verify the 4 files exist and their sizes; **never open `codes.txt`, `fctry.bin` or `qr.svg`**. `(pending v1.1.0)`
6. Flash (cookbook 6): `[A]` `--dry-run` first, show the command. `[U]` the agent asks the G3 question and waits. `[A]` the same command without `--dry-run`. `REFUSED: <reason>` -> stop, report the line; never edit a script or pass other options to get around it. `(pending v1.1.0)`
7. Bench check (cookbook 7): `[U]` the user opens the console (command `TBD (023 A)`) and pastes only the `dmt-matter ...` and `fw=` lines; `[A]` compares them with what `flash.sh` printed and with the release version; `[U]` the user compares the discriminator with the label.
8. `[U]` Label (cookbook 8): print, stick, hand the card over.
9. `[U]` Install (installer guide): all physical work, mains, A/B. The agent lists the hard rules (link) and waits.
10. `[U]` Commission (commissioning guide): the user scans the QR on the phone. The agent walks the prerequisites list (2.4 GHz, Bluetooth + Location on, same LAN) and the "if it fails" section.
11. `[A]` Finish: show `git status`; commit only the new `devices.csv` row, and only if the user asks. Report what was done.

**Never (agent hard rules, in AGENTS.md; reviewed by firmware-reviewer):** flash, press-BOOT or reset instructions while A/B may be wired (always the G3 question first); `--first` on an installed node unless the user asks for an erase; run or flash a SIM or phase-1 probe image; run `sudo`; touch `Knowledgebase/raw/`; read, print or send setup codes, QR images or `fctry.bin` to any web service or into chat; commit `production/devices/`; edit `firmware/`, `production/*.sh` or docs during a node session (report doc gaps instead); push without the user asking. Safety facts are linked from installer guide section 1, not copied.

## G3. A/B confirmation by the agent (decided: G3-A)
~~Exact question, used verbatim in `AGENTS.md` and the orchestrator line: **"A/B disconnected, node unplugged, mains off?"** Asked before every flash (incl. `--first`), every BOOT press and every factory reset; the agent continues only on an explicit yes from the user.~~ **Superseded: two questions (Q-FLASH, Q-CONNECT), see "Amendment 2026-12-05 (2)" at the end.** Still valid: anything else than an explicit yes (no answer, "not sure", partial yes) = stop. This is conversation only; `flash.sh` is not changed and stays prompt-free (D-P7).

## G4. Keeping all how-tos current (decided)
- **Covered files:** `docs/cookbook.md`, the guides it links (incl. `docs/build-from-source.md`), `AGENTS.md`, `.claude/skills/new-node/SKILL.md`, `production/README.md`, `firmware/README.md` (developer).
- **Added triggers:** a new or changed toolchain step (IDF version, host package, OS support); a new release (remove `(pending vX.Y.Z)` tags, update the cookbook status line); a renamed cookbook heading (the AGENTS.md links change with it).
- **One fact, one place:** setup commands -> cookbook 2; release / flash / provision commands -> cookbook 3, 5, 6, 11; release build -> `docs/build-from-source.md` (from `make_release.sh --help`); developer builds -> `firmware/README.md`; hard rules -> installer guide 1. AGENTS.md holds links, verification commands, stop points, the G3 question and the never-list only.
- **Who:** product-dev edits all covered files except `firmware/README.md` (firmware-dev, same task as the firmware change). If an implementer cannot write `docs/`, the orchestrator dispatches product-dev before the commit.
- **Correction to the draft:** the draft said "existing orchestrator line, extended"; `orchestrator.md` has no docs-current line today, and the user approved exactly one added orchestrator line (G2-X). The same-commit check and the release-tag grep therefore go into the CLAUDE.md rule (which the orchestrator reads at start), not into `orchestrator.md`.

## Work list for product-dev (one pass, exhaustive)
This pass is a one-time, user-approved exception to product-dev's normal path limits for `CLAUDE.md` and `.claude/agents/orchestrator.md` (user 2026-12-05, Q4). No other file may be touched.

| # | File | Change |
|---|---|---|
| W1 | `docs/build-from-source.md` (new) | Content per G1 items 1-6, GitHub markdown, short numbered steps, pending tags as listed. |
| W2 | `AGENTS.md` (new, repo root) | Section "New node" = G2 procedure steps 1-11 + G3 question (verbatim) + never-list. Links to cookbook headings by anchor; no command that is not in the cookbook except the verification commands listed in acceptance 2. Short intro: what the file is, that `docs/cookbook.md` owns all commands. |
| W3 | `.claude/skills/new-node/SKILL.md` (new) | Thin wrapper per G2 (front matter + one pointer line). No steps. |
| W4 | `docs/cookbook.md` | (a) Section 3: add one line after the numbered list, before `(pending v1.0.1)`: `No release yet, or you develop? [Build from source](build-from-source.md).` (b) Line 28, safety rule 8: `your job .` -> `your job.` (c) Espressif link on line 35: **no change**; the architect verified it 2026-12-05 (HTTP fetch: page "Get Started - ESP32-S3 - ESP-IDF Programming Guide v6.0.2", stable v6.0.2); it stays marked external. Nothing else in the cookbook. |
| W5 | `CLAUDE.md` | Replace the section "User docs must stay current" (currently lines 112-115) with the exact text below. |
| W6 | `.claude/agents/orchestrator.md` | Insert exactly one line in "Rules you enforce", directly after the line starting `- Never edit \`Knowledgebase/raw/\`` (currently line 32). Exact text below. |
| W7 | `.claude/agents/product-dev.md` | Replace the "Write only inside ..." bullet (currently line 14) with the exact text below. Nothing else. |

Not touched: `firmware/`, `production/` (scripts and README), `.claude/agents/README.md`, the product-dev row in `orchestrator.md`'s agent table, `.claude/settings*.json`, `tasks/`, the wiki (`wiki-keeper` records the decisions), `RESUME.md` (via the main session).

### W5 exact text (CLAUDE.md)
```markdown
## User docs must stay current (mandatory, user 2026-12-05; extended by task 028)
- `docs/cookbook.md` is the start-to-finish recipe for a new device; `AGENTS.md` is the agent procedure for the same flow (Claude Code: skill `new-node`). Any change to firmware behaviour, production scripts, toolchain (IDF version, host packages, OS support), hardware, wiring, enclosure or the process updates the cookbook, the guides it links and `AGENTS.md` **in the same step and commit**.
- Covered files: `docs/cookbook.md`, the guides it links (incl. `docs/build-from-source.md`), `AGENTS.md`, `.claude/skills/new-node/SKILL.md`, `production/README.md`, `firmware/README.md`. product-dev edits them, except `firmware/README.md` (firmware-dev, in the same task as the firmware change).
- Keep the guides clean, minimal, user friendly and current: short numbered steps, one fact in one place (link, do not copy), commands exactly as the committed scripts print them. `AGENTS.md` links to cookbook sections and never repeats their commands (verification commands only). A renamed cookbook heading updates the `AGENTS.md` links in the same commit.
- A step that is not possible yet carries `(pending vX.Y.Z)`; remove the tag when that release exists. At each release tag, grep the covered files for `(pending v<that version>)`; none may remain.
```

### W6 exact text (orchestrator.md, one line) (superseded, see "Amendment 2026-12-05 (2)")
~~- New node: when the user asks to set up a new node, run the `new-node` skill (procedure in root `AGENTS.md`, section "New node") yourself in the main session. Its `[A]` commands are the only non-read-only Bash you run (they write only what `provision.sh` and `flash.sh` write); `[U]` steps go to the user; before every flash, BOOT press or factory reset ask "A/B disconnected, node unplugged, mains off?" and continue only on an explicit yes.~~

(Original was a fenced `markdown` block; shown struck as plain text. The replacement line is in the amendment.)

### W7 exact text (product-dev.md, replaces the "Write only inside" bullet)
```markdown
- Write only inside the directories the spec assigns to you, from: `production/`, `docs/`, `hardware/`, `enclosure/`, `.claude/skills/new-node/`, root `AGENTS.md`, root `CHANGELOG.md`, root `README.md`. Never edit `firmware/`, `Knowledgebase/`, `tasks/` or `raw/`, nor anything in `.claude/` outside `.claude/skills/new-node/`. A needed firmware change is reported for `firmware-dev`.
```

## Interfaces
- Reads (no edits): `production/flash.sh`, `production/provision.sh`, `production/README.md`, `firmware/README.md`, `docs/` guides linked from the cookbook (installer, commissioning, flashing, wiring), tasks 023 / 024 / 025.
- Cookbook heading anchors are the interface between `AGENTS.md` and the cookbook (G4 trigger on rename).

## Wiki pages relied on
`concepts/dev-environment` (IDF install, WSL2 / usbipd, COM port, build RAM), `concepts/productization` (C process, PD8 releases in git, F docs), `concepts/firmware-architecture` s6/s7 (variants, OS5), plus the committed files above.

## Acceptance
1. **Fact check (orchestrator):** every command in the new files exists in a committed script's `--help` or in the cookbook; every fact cites a committed file or wiki page; gated steps carry `(pending vX.Y.Z)`.
2. **Command discipline:** `AGENTS.md` has no command that is not also in the cookbook, except the verification commands `uname -r`, `idf.py --version`, `qrencode --version`, `ls /dev/ttyACM0`, `sha256sum -c`, `git status`. Every cookbook link in `AGENTS.md` and `docs/build-from-source.md` resolves to an existing heading (manual check).
3. **Exact edits:** `git diff` of `CLAUDE.md`, `.claude/agents/orchestrator.md`, `.claude/agents/product-dev.md` shows exactly W5 / W6 / W7 and nothing else; `docs/cookbook.md` diff shows exactly W4 (a) and (b); no other tracked file changed except the three new files.
4. **G3 wording:** the question "A/B disconnected, node unplugged, mains off?" appears verbatim in `AGENTS.md` and in `orchestrator.md`; `production/flash.sh` unchanged.
5. **firmware-reviewer:** reads only the `AGENTS.md` never-list and the G3 wording (bus / flashing safety); findings fixed before commit.
6. **Desk walk-through (now):** a fresh agent session, given only "set up a new node", follows `AGENTS.md` on this PC with no board attached: detects the environment, verifies the tools, stops at the first pending step, lists the commands it would run next, flashes nothing and opens no secret file. The orchestrator compares the transcript with the G2 procedure.
7. **Bench walk-through (after `v1.1.0`):** the same procedure, with the user, on unit 001; done together with 024 T1 (no separate run).

## Test strategy
Docs only: no unit tests. Verification = acceptance 1-4 (static review, `git diff`, grep), 5 (independent review), 6-7 (walk-throughs).

## Implementer, model, gate
- product-dev, **sonnet** (safety wording, exact config edits and link discipline need judgment; too much for haiku). One pass for W1-W7.
- **Gate:** open (approved 2026-12-05; cookbook pass committed as `01f16ce`). Follow-ups after releases: after `v1.0.0` / `v1.0.1` (023 A): fill the `make_release.sh` usage, console command and build-cost cap, remove `v1.0.1` tags. After `v1.1.0` (024 A): remove `v1.1.0` tags, bench walk-through.

## Out of scope
Scheduling; firmware or script changes; flash.sh A/B prompt (D-P7 stands); a link-checker tool (manual check for now); PDF output; Windows-native flashing (`TBD (user, COM number)` stays in flashing.md); multi-node batch automation; `.claude/agents/README.md` and the orchestrator agent-table paths (see open items).

## Open items (not questions)
- ~~**HTTPS clone URL: `TBD (user)`.** The cookbook clone URL is SSH (`git@github.com:...`); a user without a GitHub SSH key needs the HTTPS form, if the repo is reachable for them.~~ Closed 2026-12-05 (user: "the repo is public, add the HTTPS URL"): cookbook section 2 item 2 now gives `git clone https://github.com/petertoth5/DaikinFancoilMatterThermostat.git` first, the SSH form as the alternative.
- **Console command: `TBD (023 A)`.** Console capture command for the bench check; whether boot output prints onboarding codes without a passcode: 023 A0.2c. Until then the agent asks for named lines only.
- **Path tables not updated:** `.claude/agents/README.md` line 24 and the product-dev row in `orchestrator.md`'s agent table still list only `production/`, `docs/`, `hardware/`, `enclosure/`. Outside the approved edits; aligning them needs a separate user approval (cosmetic, no behaviour change).

## Amendment 2026-12-05 (2): two safety questions; exact agent scope (user)
**Why.** firmware-reviewer (acceptance 5, 2026-12-05): the approved G3 question "A/B disconnected, node unplugged, mains off?" contradicts itself: flashing needs USB, and BOOT / factory reset need the node running. Desk walk-through (acceptance 6): stop, no-flash and no-secret checks passed; G3 coverage FAILED (factory reset via commissioning, `--update`, RO fallback and opening the console asked no question); one broken reference found (installer-guide path -> `docs/production/install-checklist.md`, which does not exist because 022 is not approved).

**User decisions 2026-12-05 (AskUserQuestion, relayed by the orchestrator).** They replace G3 and W6 (struck above) and Q3 in "Decisions".
1. **Two questions, verbatim, one yes covers one action:**
   - **Q-FLASH:** "Are the A and B wires removed from the node, and is the node powered only by USB from this PC?" Asked before every flash (incl. `--first`, `--update`, every retry, the RO fallback), every BOOT or RST press, every factory reset (incl. a reset started from the commissioning "if it fails" path) and before opening the serial console.
   - **Q-CONNECT:** "Is the node unplugged from USB and is mains off?" Asked before the user connects A/B.
   - Only an explicit yes continues; anything else = stop (G3 rule kept). A yes is not reused for a second action or a retry. `flash.sh` stays prompt-free (D-P7). Consequence (inferred): resetting or re-flashing an installed node means taking it off A/B first.
2. **Orchestrator line = exact `[A]` list.** The user chose the option (exact `[A]` list), not a literal text. The line applied in `.claude/agents/orchestrator.md` (line 33, same position as W6) was written from the orchestrator's brief, not from an earlier draft in this amendment; both express the approved option. Applied line, verbatim:
```markdown
- New node: when the user asks to set up a new node, run the `new-node` skill (procedure in root `AGENTS.md`, section "New node") yourself in the main session. Its `[A]` steps are the only non-read-only Bash you run, and only those AGENTS.md lists: `provision.sh`, `flash.sh`, `git pull` (ask first if the tree has changes), the ESP-IDF clone with `./install.sh` (writes `~/esp` and `~/.espressif`, after the user agrees to the download), and a commit of the new `production/devices.csv` row only if the user asks. No `sudo`, no other file writes, no push. `[U]` steps go to the user. Ask the safety questions exactly as AGENTS.md defines them (Q-FLASH, Q-CONNECT) and continue only on an explicit yes.
```

**Never-list additions (AGENTS.md; replace the first never-list item and the `--first` item).**
- No flash, serial console, BOOT / RST press or factory reset without a fresh Q-FLASH yes for that action.
- Never tell the user to hold BOOT or RST while powering the node up.
- A/B only to a node that passed step 7 on the release image.
- Flash only images from `production/releases/<version>/` after the `sha256sum -c` check; never a local or worktree build.
- No workaround for `REFUSED:`, including running `esptool` or `idf.py` directly.
- No flashing while the panel or a mains-side supply is connected to the node.
- `--first` only with the user's explicit consent to lose all pairings.
- Never read the contents of `production/devices/` (file existence and sizes only).

**Other fixes in the same round (product-dev).**
- `AGENTS.md`: G2 steps 6, 7, 9, 10 and cookbook 11 / 12 / 13 paths use Q-FLASH / Q-CONNECT as in decision 1; the questions verbatim; never-list as above.
- `.claude/agents/orchestrator.md`: replace the W6 line with the text in decision 2 (user-approved; nothing else in the file).
- W3 `.claude/skills/new-node/SKILL.md`: a second body line is allowed (reviewer suggestion, applied): "Never flash, open the console, press BOOT/RST or reset without a fresh yes to Q-FLASH in AGENTS.md." Still no steps of its own.
- `docs/cookbook.md` status line (line 5): step 12 is untested until 024 T1.5; step 13 item 2 (RO re-flash) needs a release. Only steps 1, 2, 4, 9, 10 work today without that note.
- The reference reached from the installer guide to `docs/production/install-checklist.md` becomes `TBD (022)` (no link, no path, until 022 is approved). Today the only occurrence of the path in `docs/` is `docs/flashing.md` line 76 (linked from cookbook 13); product-dev confirms with `grep -rn install-checklist docs AGENTS.md` returning no hits outside `TBD (022)` text.

**Acceptance changes.**
- Acceptance 2: the allowed extra commands in `AGENTS.md` are extended to what it legitimately uses: `ls production/releases/`, `ls ~/esp/esp-idf-v6.0.2`, `ls /dev/ttyACM*`, and step 11 `git add production/devices.csv` + commit (only on user request). Step 5 may pass `--dev` for dev boards (documented in `production/README.md` and the `provision.sh` / `dmt_mfg.py` help). Cookbook section 5 mentions `--dev` in a later docs pass only if needed.
- Acceptance 4 now reads: Q-FLASH and Q-CONNECT appear verbatim in `AGENTS.md`; `orchestrator.md` holds the decision 2 line and references them by name only (no copy of the questions); the old single question appears nowhere outside this task file; `production/flash.sh` unchanged.
- Acceptance 5: firmware-reviewer re-reads the never-list and both questions.
- Acceptance 6: **re-run the desk walk-through after this fix round** (fresh agent session); it must also cover factory reset via commissioning, `--update`, the RO fallback and opening the console, each with its own Q-FLASH, and must hit no broken link.

**Second desk walk-through (2026-12-05).** Stopped at step 3 (no release), flashed nothing, opened no secret file; all `AGENTS.md` links resolve. Remaining findings handled in fix round 2: BOOT/RST wording "while powering up or pressing RST"; the ttyACM0-absent rule in step 2; cookbook 13 item 2 "A/B disconnected". Its point "linked guides lack Q-FLASH" is out of scope: Q-FLASH / Q-CONNECT are agent conversation checks; the human guides carry the hard rule "A/B disconnected" in the step headings. Still open: console command `TBD (023 A)`; IDF clone literal command `TBD (user)`; ~~HTTPS URL `TBD (user)`~~ (closed 2026-12-05, see the "HTTPS clone URL" open item above); the user-guide factory-reset hazard stays until 024 T1.5.
