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
cd "$SCRIPT_DIR"

# Gradle receives all the arguments of the program in a single property.
RUN_ARGS="${DATA_FILE}"
for argument in "$@"; do
  RUN_ARGS="${RUN_ARGS}|${argument}"
done

exec gradle --quiet :testsuite:OfflineExamples:PolygonTriangulation:runMain \
  -PrunMainClass=PolygonTriangulation \
  -PrunArgs="${RUN_ARGS}"
