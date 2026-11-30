#!/bin/sh
# Builds and runs the Motif + OpenGL 1.2 variant
SCRIPT_DIR=`dirname "$0"`
exec sh "$SCRIPT_DIR/runVariant.sh" xm_opengl1 "$@"
