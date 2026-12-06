#!/bin/sh
# Usage: ./run.sh [model.md2] [--events file] [--commands file]
#                 [--select elementName type]
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  Md2MeshExample ./build/Md2MeshExample "$@"
