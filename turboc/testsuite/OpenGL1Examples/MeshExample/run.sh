#!/bin/sh
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
if [ "$#" -eq 0 ]; then
    set -- ../../../../etc/geometry/cow.obj
fi
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  MeshExample ./build/MeshExample "$@"
