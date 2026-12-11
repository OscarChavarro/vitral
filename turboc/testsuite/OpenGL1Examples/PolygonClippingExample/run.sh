#!/bin/sh
# Usage: ./run.sh [--offline] [--output FILE] [--fixture FIXTURE] [--[no-]wires]
#                 [--[no-]surfaces] [--[no-]points] [--tessellation-mode MODE]
#                 [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
# (./run.sh --help lists the options)
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  PolygonClippingExample ./build/PolygonClippingExample "$@"
