#!/usr/bin/env bash
# Runs a variant of Sketchpad: the one of SKETCHPAD_VARIANT (vulkan14,
# tek4014 or headless). By default vulkan14, or tek4014 where Vulkan 1.4 is
# not installed.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VARIANT="${SKETCHPAD_VARIANT:-}"
if [ -z "$VARIANT" ]; then
    CPP_DIR="$SCRIPT_DIR/../../.."
    BUILD_DIR="${VITRAL_CPP_BUILD_DIR:-$CPP_DIR/build}"
    # Configures the shared tree the first time; the list of targets says
    # whether the variant of Vulkan is there
    [ -f "$BUILD_DIR/CMakeCache.txt" ] || "$CPP_DIR/scripts/buildSharedTarget.sh" --quiet SketchpadHeadless
    VARIANT=tek4014
    TARGETS="$(cmake --build "$BUILD_DIR" --target help)"
    if [[ "$TARGETS" == *SketchpadVulkan14* ]]; then
        VARIANT=vulkan14
    fi
fi
case "$VARIANT" in
    vulkan14) exec "$SCRIPT_DIR/runVulkan14.sh" "$@" ;;
    tek4014)  exec "$SCRIPT_DIR/runTek4014.sh" "$@" ;;
    headless) exec "$SCRIPT_DIR/runHeadless.sh" "$@" ;;
    *)
        echo "Unknown SKETCHPAD_VARIANT: $VARIANT" >&2
        exit 1
        ;;
esac
