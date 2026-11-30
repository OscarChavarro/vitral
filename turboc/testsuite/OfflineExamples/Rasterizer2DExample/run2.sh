#!/bin/sh
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
exec sh "$SCRIPT_DIR/run.sh" polygon output2.ppm
