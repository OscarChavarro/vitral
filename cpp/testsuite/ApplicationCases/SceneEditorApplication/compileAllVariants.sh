#!/usr/bin/env bash
set -uo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VARIANTS=(xaw_opengl1 xaw_opengl4 xm_opengl1 xm_opengl4 gtk4_opengl4 x11_framebuffer)
FAILED=()
CPP_DIR="$(cd "$ROOT_DIR/../../.." && pwd)"
source "$CPP_DIR/scripts/buildJobs.sh"

# Every variant uses the vitral_base of the shared tree cpp/build
if ! "$CPP_DIR/scripts/buildSharedTarget.sh" vitral_base; then
    echo "vitral_base of the shared tree cpp/build could not be built" >&2
    exit 1
fi

for VARIANT in "${VARIANTS[@]}"; do
    BUILD_DIR="$ROOT_DIR/build-cmake-$VARIANT"
    echo "==> Building $VARIANT"
    if ! cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSCENE_EDITOR_VARIANT="$VARIANT"; then
        FAILED+=("$VARIANT (configure)")
        continue
    fi
    if ! cmake --build "$BUILD_DIR" --config Release -j"$JOBS"; then
        FAILED+=("$VARIANT (build)")
        continue
    fi
done

if (( ${#FAILED[@]} > 0 )); then
    echo
    echo "The following SceneEditorApplication variants could not be built:" >&2
    for ITEM in "${FAILED[@]}"; do
        echo "  - $ITEM" >&2
    done
fi

exit 0
