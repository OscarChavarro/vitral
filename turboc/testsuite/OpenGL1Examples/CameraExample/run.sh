#!/bin/sh
# Usage: ./run.sh [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
# (./run.sh --help lists the options)
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  CameraExample ./build/CameraExample "$@"
