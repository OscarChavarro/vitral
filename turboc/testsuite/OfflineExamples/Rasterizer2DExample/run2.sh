#!/bin/sh
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/run.sh" --mode polygon --output output2.ppm
