#!/bin/sh
# Thin wrapper: checks the IDF environment, then runs tools/dmt_mfg.py provision.
# Never flashes, never opens a port. See production/README.md, step 2.
set -eu

here=$(cd "$(dirname "$0")" && pwd)

case "${1:-}" in
  -h|--help)
    echo "Usage: production/provision.sh --serial NNN --board <id> --module <max485-m|max3485> --release vX.Y.Z [--dev]"
    echo "Run with the IDF environment exported: . ~/esp/esp-idf-v6.0.2/export.sh"
    exit 0 ;;
esac

if [ -z "${IDF_PATH:-}" ]; then
  echo "provision.sh: IDF_PATH not set. Run: . ~/esp/esp-idf-v6.0.2/export.sh" >&2
  exit 1
fi
if ! python -c "import cryptography" 2>/dev/null; then
  echo "provision.sh: python 'cryptography' not importable. Use the IDF Python environment." >&2
  exit 1
fi

exec python "$here/tools/dmt_mfg.py" provision "$@"
