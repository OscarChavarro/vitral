#!/usr/bin/env bash
# Coverage of base/src/main by the unit tests of base. Builds base alone, with
# gcov instrumentation, in the git-ignored folder build-coverage, runs the
# tests in parallel and writes build-coverage/report/index.html (needs gcovr).
# The optional first argument is the number of parallel jobs.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build-coverage"
JOBS="${1:-$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"

cmake -S "$ROOT_DIR/base" -B "$BUILD_DIR" -DWITH_JPEG=ON \
  -DVITRAL_BASE_ISOLATED_OUTPUT=ON -DVITRAL_COVERAGE=ON
cmake --build "$BUILD_DIR" -j"$JOBS"

# The counters are accumulated between runs: start from zero
find "$BUILD_DIR" -name '*.gcda' -delete
ctest --test-dir "$BUILD_DIR" -j"$JOBS" --output-on-failure

mkdir -p "$BUILD_DIR/report"
gcovr -j "$JOBS" --root "$ROOT_DIR/base/src/main" \
  --object-directory "$BUILD_DIR" --exclude-throw-branches \
  --html-details "$BUILD_DIR/report/index.html" --print-summary "$BUILD_DIR"
echo "Report: $BUILD_DIR/report/index.html"
