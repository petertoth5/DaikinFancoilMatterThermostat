# DaikinFancoilMatterThermostat

A Matter thermostat for Daikin fancoils. It controls EKRTCTRL1 / EKWHCTRL1 wall controls (INN-FR-B32 board) over their Modbus RTU serial interface (RS485, 9600 8N1).

Status: firmware in development; production tooling on `main`; see `RESUME.md`.

**Start here:** [docs/cookbook.md](docs/cookbook.md).

## Repository layout

| Path | Purpose |
|---|---|
| `Knowledgebase/raw/` | Unedited source documents (manuals, datasheets). Never modified. |
| `Knowledgebase/wiki/` | Markdown knowledge base maintained by the AI agent: summaries, concepts, entities, cross-references. Start at [`index.md`](Knowledgebase/wiki/index.md). |
| `firmware/` | ESP-IDF v6.0.2 project skeleton (esp32s3); components only from the ESP registry. |
| `.claude/skills/` | `/capture`, `/sync` and `/lint` commands that maintain the wiki. |
| `.claude/agents/` | Task-specific agents, see [`README.md`](.claude/agents/README.md). |
| `RESUME.md` | Short hand-over note and start prompt so any session can continue the work. |
| `CLAUDE.md` | Rules for agents working in this repo. |

## Working with the LLM wiki

- `/capture` – ingest new documents added to `raw/`
- `/sync` – reconcile wiki and raw sources
- `/lint` – check the wiki for contradictions, orphans and dangling sources

To continue development in a fresh session, paste the start prompt from [`RESUME.md`](RESUME.md).
