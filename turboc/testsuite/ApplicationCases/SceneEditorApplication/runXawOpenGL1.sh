#!/bin/sh
# Builds and runs the Athena (Xaw) + OpenGL 1.2 variant
SCRIPT_DIR=`dirname "$0"`
exec sh "$SCRIPT_DIR/runVariant.sh" xaw_opengl1 "$@"
