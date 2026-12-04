#!/usr/bin/env bash
# Triangulates a polygon. The options are the ones of the program: see README.md.
set -euo pipefail

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <polygon_file> [options]" >&2
  exit 1
fi

# The program runs from its own directory: resolve the file from the caller's.
DATA_FILE="$1"
shift
if [[ "${DATA_FILE}" != /* ]]; then
  DATA_FILE="$(pwd)/${DATA_FILE}"
fi
if [[ ! -f "${DATA_FILE}" ]]; then
  echo "Data file not found: ${DATA_FILE}" >&2
  exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TYPESCRIPT_DIR="$(cd "$SCRIPT_DIR/../../.." && pwd)"

# The example consumes the `base` and `fs` Vitral modules as built packages,
# so their workspace outputs must exist before this project is compiled.
npm --silent --prefix "$TYPESCRIPT_DIR" run build >&2
npm --silent --prefix "$SCRIPT_DIR" run build >&2

cd "$SCRIPT_DIR"
exec node dist/PolygonTriangulation.js "${DATA_FILE}" "$@"
