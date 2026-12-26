#!/usr/bin/env bash
# Sketchpad on the Tektronix 4014 that xterm emulates (its "Tek window"). To
# use the present terminal, for example a real 4014, set
# SKETCHPAD_TERMINAL=here.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$SCRIPT_DIR/../../../scripts/buildSharedTarget.sh" --quiet SketchpadTek4014
cd "$SCRIPT_DIR"

# The help is for the terminal where it was asked for
for argument in "$@"; do
    case "$argument" in
        -h|--help|--print-configuration) exec ./build/SketchpadTek4014 "$@" ;;
    esac
done
if [ "${SKETCHPAD_TERMINAL:-xterm}" = "here" ]; then
    exec ./build/SketchpadTek4014 "$@"
fi
if ! command -v xterm > /dev/null; then
    echo "xterm is needed (or a Tektronix 4014, with SKETCHPAD_TERMINAL=here)" >&2
    exit 1
fi
# In graphic input xterm shows the pen as the cursor "tcross", which is small and
# depends on the theme of the desktop. This theme has only that cursor, as the
# large crosshair of the terminal, and is used only by this xterm. One pixel
# wide and without border: xterm paints it with the colors of its window.
export XCURSOR_PATH="$SCRIPT_DIR/../../../../etc/sketchpad/cursors"
export XCURSOR_THEME=tektronix4014
exec xterm -t -xrm '*tekGeometry: 1024x780' -title Sketchpad -e ./build/SketchpadTek4014 "$@"
