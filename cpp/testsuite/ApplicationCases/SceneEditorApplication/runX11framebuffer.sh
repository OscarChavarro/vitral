#!/usr/bin/env bash
# The scene editor on the framebuffer GUI of the toolkit over its Xlib backend:
# one X11 window drawn with Xlib primitives and core fonts, with CPU rendered
# viewports (no OpenGL, no Xt). Options: -geometry WxH+X+Y (by default the
# window fills the work area of the desktop, maximized), -fn FONT (by default
# 10x20, 9x15, 8x13 or fixed), -display DISPLAY, -title TEXT, -iconic,
# --no-shared-memory (images through the X connection even when the MIT-SHM
# extension is usable) and --gui-language NAME; --help lists them all.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VARIANT="x11_framebuffer"
BUILD_DIR="$ROOT_DIR/build-cmake-$VARIANT"

CPP_DIR="$(cd "$ROOT_DIR/../../.." && pwd)"
source "$CPP_DIR/scripts/buildJobs.sh"
# The variant uses the vitral_base of the shared tree cpp/build
"$CPP_DIR/scripts/buildSharedTarget.sh" vitral_base
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSCENE_EDITOR_VARIANT="$VARIANT"
cmake --build "$BUILD_DIR" --config Release -j"$JOBS"
# The application finds etc/ relative to this folder
cd "$ROOT_DIR"
"$ROOT_DIR/build/$VARIANT/SceneEditorApplication" "$@"
