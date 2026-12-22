#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VARIANT="xaw_opengl4"
BUILD_DIR="$ROOT_DIR/build-cmake-$VARIANT"

CPP_DIR="$(cd "$ROOT_DIR/../../.." && pwd)"
source "$CPP_DIR/scripts/buildJobs.sh"
# The variant uses the vitral_base of the shared tree cpp/build
"$CPP_DIR/scripts/buildSharedTarget.sh" vitral_base
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSCENE_EDITOR_VARIANT="$VARIANT"
cmake --build "$BUILD_DIR" --config Release -j"$JOBS"
"$ROOT_DIR/build/$VARIANT/SceneEditorApplication" "$@"
