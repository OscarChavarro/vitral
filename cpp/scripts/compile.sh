#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
JOBS="$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)"

CMAKE_ARGS=(-S "$ROOT_DIR" -B "$BUILD_DIR" -DWITH_JPEG=ON)

# Optional: pass OCCT_ROOT to enable the booleanSetOperator target.
# Set the environment variable before calling this script, e.g.:
#   OCCT_ROOT=/path/to/occt ./compile.sh
if [ -n "${OCCT_ROOT:-}" ]; then
  CMAKE_ARGS+=("-DOCCT_ROOT=${OCCT_ROOT}")
fi

cmake "${CMAKE_ARGS[@]}"
cmake --build "$BUILD_DIR" -j"$JOBS"
ctest --test-dir "$BUILD_DIR" -j"$JOBS" --output-on-failure

# The minimal kernel (x86_64) compiles the base library and the Scene Editor's framebuffer sources from where they
# live, without the STL and on its own libc: building it here keeps them buildable there. Build only, no QEMU run.
"$ROOT_DIR/x86_64_smp_kernel/scripts/run64.sh" -n
