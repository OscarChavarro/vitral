#!/usr/bin/env bash
# Builds (incrementally, with one job per CPU) targets of the shared cpp/build
# tree, configuring it the first time. The libraries of Vitral are built only
# there, so every program uses the same ones (cmake/vitralSharedLibraries.cmake).
#
# Usage: buildSharedTarget.sh [--quiet] TARGET...
#   --quiet  show the build log only when it fails
set -euo pipefail

CPP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${VITRAL_CPP_BUILD_DIR:-$CPP_DIR/build}"
source "$CPP_DIR/scripts/buildJobs.sh"

QUIET=false
if [ "${1:-}" = "--quiet" ]; then
    QUIET=true
    shift
fi
if [ "$#" -lt 1 ]; then
    echo "Usage: $0 [--quiet] TARGET..." >&2
    exit 2
fi

run() {
    local log
    if [ "$QUIET" = false ]; then
        "$@"
    elif ! log="$("$@" 2>&1)"; then
        echo "$log" >&2
        exit 1
    fi
}

if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    run cmake -S "$CPP_DIR" -B "$BUILD_DIR" -DWITH_JPEG=ON
fi
TARGET_ARGUMENTS=()
for TARGET in "$@"; do
    TARGET_ARGUMENTS+=(--target "$TARGET")
done
run cmake --build "$BUILD_DIR" "${TARGET_ARGUMENTS[@]}" -j"$JOBS"
