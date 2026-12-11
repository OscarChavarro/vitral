#!/usr/bin/env bash
# Runs the platform default variant; set SCENE_EDITOR_VARIANT to choose another
# one (xm_opengl4, xaw_opengl4, xm_opengl1, xaw_opengl1, gtk4_opengl4).
# The MCP automation service (--automation-service, TCP port 1234 unless
# --automation-port says otherwise) is always started, as in the Java port,
# except for the GTK4 variant, which has none.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ -z "${SCENE_EDITOR_VARIANT:-}" ]; then
    if [ "$(uname -s)" = "Darwin" ]; then
        # XQuartz exposes only legacy OpenGL through GLX (see README.md).
        SCENE_EDITOR_VARIANT="xaw_opengl1"
    else
        SCENE_EDITOR_VARIANT="xm_opengl4"
    fi
fi

case "$SCENE_EDITOR_VARIANT" in
    xm_opengl4)   LAUNCHER="runXmOpenGL4.sh" ;;
    xaw_opengl4)  LAUNCHER="runXawOpenGL4.sh" ;;
    xm_opengl1)   LAUNCHER="runXmOpenGL1.sh" ;;
    xaw_opengl1)  LAUNCHER="runXawOpenGL1.sh" ;;
    gtk4_opengl4) LAUNCHER="runGtk4OpenGL4.sh" ;;
    *)
        echo "Unknown SCENE_EDITOR_VARIANT: $SCENE_EDITOR_VARIANT" >&2
        exit 1
        ;;
esac
MCP_ARGS=()
if [ "$SCENE_EDITOR_VARIANT" != "gtk4_opengl4" ]; then
    MCP_ARGS=(--automation-service)
    for arg in "$@"; do
        if [ "$arg" = "--automation-service" ]; then MCP_ARGS=(); fi
    done
fi
# (the expansion is safe with set -u on the bash 3.2 of macOS too)
exec "$SCRIPT_DIR/$LAUNCHER" ${MCP_ARGS[@]+"${MCP_ARGS[@]}"} "$@"
