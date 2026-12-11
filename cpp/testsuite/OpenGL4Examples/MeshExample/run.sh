#!/usr/bin/env bash
# Usage: ./run.sh [--tangible-server URL] [-geometry WxH+X+Y] [-title TEXT]
#                 [-display NAME] [-iconic] [FILE]
# (./run.sh --help lists the options). Without FILE, it shows etc/geometry/cow.obj.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# FILE was given if there is an operand (an argument that is neither an option
# nor the value of one; everything after -- is an operand).
HAS_FILE=0
ARGS=("$@")
i=0
while [ "$i" -lt "${#ARGS[@]}" ]; do
    case "${ARGS[$i]}" in
        --tangible-server|-display|-geometry|-title) i=$((i + 2)) ;;
        --) i=$((i + 1)); [ "$i" -lt "${#ARGS[@]}" ] && HAS_FILE=1; break ;;
        -*) i=$((i + 1)) ;;
        *) HAS_FILE=1; break ;;
    esac
done
if [ "$HAS_FILE" -eq 0 ]; then
    set -- "$@" ../../../../etc/geometry/cow.obj
fi
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  MeshExample ./build/MeshExample "$@"
