# Release notes vX.Y.Z

Template. `make_release.sh` (task 023) copies this file into each release folder if it exists.
Fill every section. Write "none" where nothing applies. Do not delete a section.
Never put per-device codes or other secrets here.

## Release
- Version: `TBD (manifest.json)`
- Git hash: `TBD (manifest.json)`
- Board id: `TBD (manifest.json)`
- Variants: `TBD (manifest.json)` (W = production, RO = read-only fallback)
- Date: `TBD`

## User-visible changes
- `TBD` (or "none")

## Bus-relevant changes
Always present. "none" is allowed.
A change to a pin overlay, timing, polling or the write path is bus-relevant and needs a `firmware-reviewer` pass.
- `TBD` (or "none")

## Flashing notes
- Is `--update` enough (pairings kept)? `TBD`
- Is `--first` needed (erase, pairings lost)? `TBD`
- Is a new `fctry` needed? `TBD`
- Safety: flash only with A/B disconnected. See `docs/flashing.md`.

## Known issues
Copy the open items that apply from wiki `concepts/firmware-architecture` section 8 and `concepts/productization` "Risks / open items".
- `TBD`

## Verification
- build-verifier: `TBD` (result, date)
- firmware-reviewer: `TBD` (result, date)
- On-device checks run: `TBD` (list, date)
- Not run: `TBD`

## TBDs in this file
All `TBD` fields above are filled per release. Sources: `manifest.json` (task 023), the release verification record, the maintainer.
