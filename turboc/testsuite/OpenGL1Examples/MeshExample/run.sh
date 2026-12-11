#!/bin/sh
# Usage: ./run.sh [--tangible-server URL] [-geometry WxH+X+Y] [-title TEXT]
#                 [-display NAME] [-iconic] [FILE]
# (./run.sh --help lists the options). Without FILE, it shows etc/geometry/cow.obj.
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`

# FILE was given if there is an operand (an argument that is neither an option
# nor the value of one; everything after -- is an operand). --help needs none.
HAS_FILE=0
SKIP=0
ENDED=0
for ARGUMENT in "$@"; do
    if [ "$SKIP" -eq 1 ]; then
        SKIP=0
        continue
    fi
    if [ "$ENDED" -eq 0 ]; then
        case "$ARGUMENT" in
            --tangible-server|-display|-geometry|-title) SKIP=1; continue ;;
            -h|--help) HAS_FILE=1; continue ;;
            --) ENDED=1; continue ;;
            -*) continue ;;
        esac
    fi
    HAS_FILE=1
done
if [ "$HAS_FILE" -eq 0 ]; then
    set -- "$@" ../../../../etc/geometry/cow.obj
fi
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  MeshExample ./build/MeshExample "$@"
