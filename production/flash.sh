#!/usr/bin/env bash
# Flash a packaged release (production/releases/vX.Y.Z/) onto one node.
# Hard rule: flash only with A/B disconnected (default assumption, not checked). See --help and production/README.md.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RELEASES_DIR="$SCRIPT_DIR/releases"
CHIP="esp32s3"   # board YD-ESP32-S3 (wiki entities/yd-esp32-s3-coreboard)

usage() {
  cat <<'USAGE'
Usage: production/flash.sh --release vX.Y.Z --board <id> --variant w|ro (--update|--first)
                           [--fctry <file>] --port <dev> [--dry-run]

  --update   write bootloader, partition table, app. NEVER erases (pairings in nvs survive).
  --first    erase the whole flash, then write the same set. ALL PAIRINGS ARE LOST.
  --fctry    factory-data file; only if the release manifest lists a partition "fctry".
             Must be exactly the size of that partition. Required with --first once the
             release has a "fctry" partition.
  --dry-run  print the esptool command lines and exit 0; no port is opened.

Flash only with A/B disconnected (hard rule; assumed, not asked).
Run with the IDF v6.0.2 environment exported (. ~/esp/esp-idf-v6.0.2/export.sh).
USAGE
}

die() { echo "flash.sh: REFUSED: $*" >&2; exit 1; }

# Validates manifest.json, SHA256SUMS coverage and flash_args; refuses with a plain message.
# Prints: board, expected fw=, fctry offset, fctry size ("-" "-" if no fctry partition).
# Rules: SHA256SUMS must be non-empty and list manifest.json, <board>/<variant>/flash_args and every
# file named in that flash_args; each such file must be a relative path without "..", a regular
# file inside the variant folder; none may have "sim" in its name (case-insensitive; OS5, no SIM
# image in a BUS release); manifest version == --release; guard_mode w=bus-write, ro=bus (OS5);
# fctry must not overlap any other partitions[] entry.
check_release() {   # $1 release dir  $2 board  $3 variant  $4 release tag
  python3 -I - "$@" <<'PY'
import json, os, posixpath, sys
rel_dir, board, variant, tag = sys.argv[1:5]
def refuse(msg): print(msg, file=sys.stderr); sys.exit(1)
def num(x): return x if isinstance(x, int) else int(x, 0)
try:
    sums = set()
    for line in open(os.path.join(rel_dir, "SHA256SUMS")):
        parts = line.rstrip("\n").split(None, 1)
        if len(parts) == 2: sums.add(posixpath.normpath(parts[1].lstrip("*")))
    if not sums: refuse("SHA256SUMS is empty")
    def need(rel):
        if posixpath.normpath(rel) not in sums: refuse("SHA256SUMS does not list " + rel)
    vdir = board + "/" + variant
    need("manifest.json"); need(vdir + "/flash_args")
    var_real = os.path.realpath(os.path.join(rel_dir, vdir))
    OPTS = {"--flash_mode", "--flash-mode", "--flash_freq", "--flash-freq", "--flash_size", "--flash-size"}
    for line in open(os.path.join(rel_dir, vdir, "flash_args")):
        t = line.split()
        if not t: continue
        if t[0].startswith("--"):   # option line: only known "<option> <value>" pairs
            if len(t) % 2: refuse("flash_args option line has an odd token count: " + line.strip())
            for k, val in zip(t[0::2], t[1::2]):
                if k not in OPTS or "/" in val or val.startswith("0x") or val.startswith("-") or os.path.isfile(os.path.join(var_real, val)):
                    refuse("flash_args option line not allowed (only %s, each with one plain value): %s" % ("/".join(sorted(OPTS)), line.strip()))
            continue
        if len(t) != 2: refuse("flash_args line not '<offset> <file>': " + line.strip())
        num(t[0]); f = t[1]
        if f.startswith("/") or ".." in f.split("/"): refuse("flash_args path not allowed: " + f)
        real = os.path.realpath(os.path.join(var_real, f))
        if not real.startswith(var_real + os.sep) or not os.path.isfile(real):
            refuse("flash_args file is not a regular file inside " + vdir + ": " + f)
        if "sim" in (os.path.basename(f) + os.path.basename(real)).lower(): refuse("flash_args names a SIM image, never flash it in a BUS release: " + f)
        need(vdir + "/" + f)
    m = json.load(open(os.path.join(rel_dir, "manifest.json")))
    if m["version"] != tag[1:]: refuse("manifest version '%s' does not match --release %s" % (m["version"], tag))
    if m["board"] != board: refuse("manifest board '%s' does not match --board '%s'" % (m["board"], board))
    v = m["variants"][variant]
    want = {"w": "bus-write", "ro": "bus"}[variant]
    if v["guard_mode"] != want: refuse("manifest guard_mode '%s' for variant %s, expected '%s'" % (v["guard_mode"], variant, want))
    parts = v["partitions"]
    fctry = [p for p in parts if p["name"] == "fctry"]
    if fctry:
        lo = num(fctry[0]["offset"]); hi = lo + num(fctry[0]["size"])
        for p in parts:
            if p is fctry[0]: continue
            plo = num(p["offset"]); phi = plo + num(p["size"])
            if lo < phi and plo < hi: refuse("partition 'fctry' overlaps '%s'" % p["name"])
    print(m["board"]); print(m["version"] + "+" + m["git_short"])
    if fctry: print("0x%x" % lo); print(hi - lo)
    else: print("-"); print("-")
except SystemExit: raise
except (KeyError, TypeError, ValueError, OSError) as e:
    refuse("manifest/release not usable (%s: %s)" % (type(e).__name__, e))
PY
}

# IDF v6.0.2 = tools/cmake/version.cmake of the tree in $IDF_PATH (set by export.sh) says 6.0.2.
check_tools() {   # $1 = die (real run) | warn (dry run)
  local ver="" problem=""
  [ -z "${IDF_PATH:-}" ] || ver="$(sed -n 's/^set(IDF_VERSION_[A-Z]* \([0-9]*\))$/\1/p' "$IDF_PATH/tools/cmake/version.cmake" 2>/dev/null | paste -sd.)"
  if [ "$ver" != "6.0.2" ]; then problem="IDF v6.0.2 environment not active (IDF_PATH='${IDF_PATH:-}', version '${ver:-unknown}'); run: . ~/esp/esp-idf-v6.0.2/export.sh"
  elif ! python -m esptool version >/dev/null 2>&1; then problem="'python -m esptool version' fails in this environment"; fi
  [ -z "$problem" ] || { [ "$1" = warn ] && echo "WARNING (dry run only): $problem" >&2 || die "$problem"; }
}

# Option value must exist, be non-empty and not look like an option.
optval() { [ $# -ge 2 ] && [ -n "$2" ] && [[ "$2" != -* ]] || die "$1 needs a value (missing, empty or starting with '-')"; }

RELEASE="" BOARD="" VARIANT="" MODE="" FCTRY="" PORT="" DRY=0
while [ $# -gt 0 ]; do
  case "$1" in
    --release) optval "$@"; RELEASE="$2"; shift 2 ;;
    --board)   optval "$@"; BOARD="$2"; shift 2 ;;
    --variant) optval "$@"; VARIANT="$2"; shift 2 ;;
    --update)  [ -z "$MODE" ] || die "give only one of --update / --first"; MODE=update; shift ;;
    --first)   [ -z "$MODE" ] || die "give only one of --update / --first"; MODE=first; shift ;;
    --fctry)   optval "$@"; FCTRY="$2"; shift 2 ;;
    --port)    optval "$@"; PORT="$2"; shift 2 ;;
    --dry-run) DRY=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; die "unknown option: $1" ;;
  esac
done

[ -n "$RELEASE" ] && [ -n "$BOARD" ] && [ -n "$VARIANT" ] && [ -n "$MODE" ] && [ -n "$PORT" ] \
  || { usage >&2; die "--release, --board, --variant, --update|--first and --port are mandatory"; }
[[ "$RELEASE" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "--release must look like v1.2.3"
[[ "$BOARD" =~ ^[A-Za-z0-9][A-Za-z0-9_-]*$ ]] || die "bad --board id: $BOARD"
case "$VARIANT" in w|ro) ;; *) die "--variant must be w or ro (got '$VARIANT'; releases have no other variant)" ;; esac

REL_DIR="$RELEASES_DIR/$RELEASE"
VAR_DIR="$REL_DIR/$BOARD/$VARIANT"
[ -d "$REL_DIR" ] || die "no such release folder: $REL_DIR"
[ -d "$VAR_DIR" ] || die "no such variant folder: $VAR_DIR"

# 1. Reminder (no prompt, D-P7): first output, before anything else touches the release or esptool.
echo "Reminder: flash only with A/B disconnected (hard rule)."
if [ "$MODE" = first ]; then
  echo "!!! --first ERASES THE WHOLE FLASH. ALL PAIRINGS WILL BE LOST AND A FRESH COMMISSIONING IS NEEDED. !!!"
fi

# 2. Checksums. Entries must be relative paths without ".." (checked before sha256sum reads anything).
[ -s "$REL_DIR/SHA256SUMS" ] || die "missing or empty $REL_DIR/SHA256SUMS"
BADSUM="$(sed -E 's/^[^ ]+ [ *]?//' "$REL_DIR/SHA256SUMS" | grep -E '^/|(^|/)\.\.(/|$)' || true)"
[ -z "$BADSUM" ] || die "SHA256SUMS has an absolute or '..' path: $(head -n1 <<<"$BADSUM")"
(cd "$REL_DIR" && sha256sum -c --quiet SHA256SUMS) || die "SHA256SUMS check failed; release is damaged or modified"
echo "SHA256SUMS OK"

[ -f "$VAR_DIR/flash_args" ] || die "missing $VAR_DIR/flash_args"
CHECKED="$(check_release "$REL_DIR" "$BOARD" "$VARIANT" "$RELEASE")" || die "release check failed (see line above)"
{ read -r _; read -r EXPECT_FW; read -r FCTRY_OFF; read -r FCTRY_SIZE; } <<<"$CHECKED"

# 5. fctry rules.
if [ -n "$FCTRY" ]; then
  [ "$FCTRY_OFF" != "-" ] || die "--fctry given but the release has no 'fctry' partition"
  [ -f "$FCTRY" ] || die "fctry file not found: $FCTRY"
  FCTRY="$(cd "$(dirname "$FCTRY")" && pwd)/$(basename "$FCTRY")"
  size="$(stat -c %s "$FCTRY")"
  [ "$size" -eq "$FCTRY_SIZE" ] || die "fctry file is $size bytes, partition 'fctry' is exactly $FCTRY_SIZE (use the file made by dmt_mfg.py)"
  [ "$MODE" != update ] || echo "WARNING: --update with --fctry replaces this node's commissioning data (fctry partition)." >&2
elif [ "$MODE" = first ] && [ "$FCTRY_OFF" != "-" ]; then
  die "--first needs --fctry: this release has a 'fctry' partition and an erased node has no commissioning data"
fi

# esptool (external, IDF v6.0.2): "python -m esptool --chip <target>" is what IDF itself uses,
# components/esptool_py/project_include.cmake:366-368; "write-flash @flash_args" at :199;
# "erase-flash" at :679 (target 676-680). --before/--after are left at esptool/IDF defaults.
ESPTOOL=(python -m esptool --chip "$CHIP" --port "$PORT")
WRITE=("${ESPTOOL[@]}" write-flash "@flash_args")
[ -z "$FCTRY" ] || WRITE+=("$FCTRY_OFF" "$FCTRY")

show() { printf '%q ' "$@"; echo; }
echo "Working directory for esptool: $VAR_DIR"
if [ "$MODE" = first ]; then show "${ESPTOOL[@]}" erase-flash; fi
show "${WRITE[@]}"

if [ "$DRY" -eq 1 ]; then
  check_tools warn
  echo "(dry run: nothing executed, no port opened)"
  exit 0
fi

check_tools die
cd "$VAR_DIR"
if [ "$MODE" = first ]; then
  "${ESPTOOL[@]}" erase-flash
  "${WRITE[@]}" || { echo "flash.sh: WRITE FAILED AFTER ERASE: the node is erased. Re-run with --first and --fctry; A/B stay disconnected." >&2; exit 1; }
else
  "${WRITE[@]}"
fi

cat <<EOT
Flashed. Check the boot lines on the console (RESUME.md hard rules still apply):
  variant w : dmt-matter source=bus writes=matter
  variant ro: dmt-matter source=bus writes=none
  header    : fw=$EXPECT_FW
EOT
