#!/usr/bin/env bash
# Builds the svgalib Scene Editor and runs it. svgalib in NoHelper mode needs root and a real virtual console (tty1,
# ...): it does not work over SSH or inside X. Options: [--gui-language NAME] [--video-mode NAME], see
# `sceneEditor --help`.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT_DIR/build-cmake"

CPP_DIR="$(cd "$ROOT_DIR/../../.." && pwd)"
source "$CPP_DIR/scripts/buildJobs.sh"

# The program uses the vitral_base of the shared tree cpp/build
"$CPP_DIR/scripts/buildSharedTarget.sh" vitral_base
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$JOBS"
if [ "$(id -u)" -eq 0 ]; then
    "$ROOT_DIR/build/sceneEditor" "$@"
else
    sudo "$ROOT_DIR/build/sceneEditor" "$@"
fi
