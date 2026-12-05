# Enclosure

Audience: whoever prints and fits the node case (today: the project owner, who designs the case in Fusion 360).
Task: [tasks/027-enclosure.md](../tasks/027-enclosure.md), amendment 2026-12-05. Facts: wiki `concepts/productization` E and `sources/case-v3-0-fusion`.

## Safety (read first)
- **Never mains inside the printed case.** The plastic is not flame-rated. A supply with mains terminals goes in its own rated enclosure.
- Fit tests and prints are done with the node **unpowered** and the A/B bus lead **disconnected**. Never touch the "+ A B -" terminals or CP on the panel. The full hard rules: [installer guide section 1](../docs/installer-guide.md#1-hard-rules-read-first).
- Connect or disconnect A/B only with the node unpowered and mains off. Press BOOT only while the node runs, never while powering up.

## Current version
**V3.0, status `prototype`**: [v3.0/README.md](v3.0/README.md). It is a fit-test prototype: no label recess, BOOT pin-hole, LED window, strain relief or wall fixing yet (planned for the next version, user 2026-12-05).

| Version | Status | Folder |
|---|---|---|
| V3.0 | prototype | [v3.0](v3.0/README.md) |

Status values: `prototype` (exists, not printed or not fit-tested), `fit-tested` (P1-P9 started, not all pass), `accepted` (check report without `fail` and P1-P9 all pass).

## Print settings
- Material: **PETG or ASA, not PLA**. A PLA print is for a fit test only (wiki E).
- Orientation, nozzle, layer height, infill: `TBD (user)`, recorded per version in its README.

## Accept a version
1. Run the mesh check (below). The report in the version README must have no `fail`.
2. Print the Box and the Lid (P1), then P2-P9 with the node unpowered and A/B disconnected, except P7 and P8:
   - P2 fit: board and module seat without force, the lid closes.
   - P3 access: USB-C plug seats, A/B terminal mates from outside, BOOT pin reaches the button, PWR LED visible.
   - P4 label fits the recess, QR scans with the phone.
   - P5 strain relief holds. P6 no conductive part touches another.
   - P7 powered by USB, A/B still disconnected: after 1 h with the lid closed the case is not more than warm.
   - P8 RSSI with the lid closed better than about -70 dBm at the planned spot.
   - P9 record results, photos and the version.
3. Stop if a part must be forced in, any conductor is exposed, P8 is clearly below target, or the case gets more than warm.

## Mesh check
Python 3 standard library only, no install:

    python3 enclosure/tools/mesh_check.py enclosure/v<X.Y>/<file>.3mf [--probe x,y,z,axis ...]
    python3 -m unittest enclosure/tools/test_mesh_check.py

- Prints per object the bounding box (mm), triangle count and closed-mesh result.
- `--probe x,y,z,axis` lists the surface crossings along the line through (x,y,z) parallel to `axis` (x, y or z). Two crossings give a wall thickness, none means a hole at that point. Write negative values as `--probe=-24,10,50,y`.
- The probes for each version are in `enclosure/v<X.Y>/checks.txt`.

## Add a version
1. Create `enclosure/v<X.Y>/` and export straight into it, with your Fusion names and number: 3MF (required), F3D (editable original), STEP (optional).
2. Ask for the check report: the agent writes `checks.txt` and the README of that version.
3. Agents never modify, re-export or rename the CAD files. They write only the READMEs, `checks.txt` and `enclosure/tools/`.

The V3.0 originals also stay in `Knowledgebase/raw/` (read-only).
