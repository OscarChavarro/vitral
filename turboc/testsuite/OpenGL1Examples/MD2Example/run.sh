#!/bin/sh
# Usage: ./run.sh [--events FILE] [--commands FILE] [--select NAME TYPE]
#                 [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
#                 [MODEL.md2]
# (./run.sh --help lists the options)
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  Md2MeshExample ./build/Md2MeshExample "$@"
