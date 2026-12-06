#!/usr/bin/env bash
# Coverage of all enabled C++ libraries, including the graphics adapters.
# Run under xvfb-run on headless Linux to exercise the graphics tests.
# The optional first argument is the number of jobs; remaining arguments
# are passed to CMake (for example -DVITRAL_XT_WIDGET_SET=xaw).
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${VITRAL_COVERAGE_BUILD_DIR:-$ROOT_DIR/build-coverage-all}"
JOBS="${1:-$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
if [ "$#" -gt 0 ]; then shift; fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug -DWITH_JPEG=ON \
  -DVITRAL_BASE_ISOLATED_OUTPUT=ON -DVITRAL_COVERAGE=ON \
  -DVITRAL_BUILD_TESTS=ON "$@"
cmake --build "$BUILD_DIR" --target vitral_unit_tests -j"$JOBS"

# The counters are accumulated between runs: start from zero
find "$BUILD_DIR" -name '*.gcda' -delete
ctest --test-dir "$BUILD_DIR" -j"$JOBS" --output-on-failure

mkdir -p "$BUILD_DIR/report"
gcovr -j "$JOBS" --root "$ROOT_DIR" --filter "$ROOT_DIR/[^/]+/src/main/" \
  --object-directory "$BUILD_DIR" --exclude-throw-branches \
  --html-details "$BUILD_DIR/report/index.html" \
  --json "$BUILD_DIR/report/coverage.json" \
  --json-summary "$BUILD_DIR/report/summary.json" --print-summary "$BUILD_DIR"
echo "Report: $BUILD_DIR/report/index.html"
