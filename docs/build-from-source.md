# Build from source

**Audience:** the maintainer or developer who has to compile the firmware. Everyone else flashes a release: [cookbook section 3](cookbook.md#3-get-the-latest-firmware).
**Status:** no release exists yet. Steps tagged `(pending vX.Y.Z)` need that release.

## 1. When you need it
1. No release folder exists yet (today; the first one is `v1.0.1`).
2. You are the maintainer making a new release.
3. You develop the firmware.
4. A different board is not a build step. A new board profile is a firmware task (task 023 A, pin overlay, bus-touching, reviewed by `firmware-reviewer`).
5. Otherwise use the release path in the [cookbook](cookbook.md#3-get-the-latest-firmware).

## 2. What to build from
1. A release tag after `v1.0.0`: `git checkout vX.Y.Z`. Or `main`, for a new release.
2. Never a `wip/*` branch.

(pending v1.0.0)

## 3. Make a release (maintainer)
1. Set up the PC and activate the IDF: [cookbook section 2](cookbook.md#2-set-up-your-pc-once).
2. In `firmware/matter` (clean tree required): `tools/make_release.sh --board yd-esp32-s3-n16r8`
3. It runs `rm -rf build build_ro`, builds W and RO, and writes `production/releases/v<ver>/`.
4. Flash it: [cookbook section 6](cookbook.md#6-flash-a-new-node-ab-disconnected).
5. Command text is copied from the script's `--help` at task 023 A acceptance.

(pending v1.0.1)

## 4. Variants
| Variant | Build dir | Guard mode |
|---|---|---|
| `w` | `build/` | `bus-write` |
| `ro` | `build_ro/` | `bus` |

SIM (`build_sim/`) is a developer overlay. It is never in a release and `flash.sh` refuses it. **Never run it with A/B wired** (it does not drive DE).

## 5. Build cost
1. A clean Matter build takes about 26 min (wiki `concepts/dev-environment`).
2. With about 7 GB RAM, cap the jobs: `cmake --build build -j2` ([firmware/README.md](../firmware/README.md)).
3. Whether `make_release.sh` needs a cap: `TBD (023 A)`.

## 6. Developer builds
`idf.py` per build dir, host tests and `libbsd-dev`: [firmware/README.md](../firmware/README.md).
Developer images go on the bench only, with A/B disconnected.
