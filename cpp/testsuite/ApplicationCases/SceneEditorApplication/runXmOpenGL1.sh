#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VARIANT="xm_opengl1"
BUILD_DIR="$ROOT_DIR/build-cmake-$VARIANT"

CPP_DIR="$(cd "$ROOT_DIR/../../.." && pwd)"
source "$CPP_DIR/scripts/buildJobs.sh"
# The variant uses the vitral_base of the shared tree cpp/build
"$CPP_DIR/scripts/buildSharedTarget.sh" vitral_base
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSCENE_EDITOR_VARIANT="$VARIANT"
cmake --build "$BUILD_DIR" --config Release -j"$JOBS"

# Homebrew Mesa uses indirect GLX with XQuartz on macOS.
if [[ "$(uname)" == "Darwin" ]]; then
    export LIBGL_ALWAYS_INDIRECT="${LIBGL_ALWAYS_INDIRECT:-1}"
    source "$ROOT_DIR/prepareHomebrewX11Locale.sh"
    prepare_homebrew_x11_locale
fi
"$ROOT_DIR/build/$VARIANT/SceneEditorApplication" "$@"
