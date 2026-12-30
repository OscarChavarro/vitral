#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
source "$ROOT_DIR/scripts/buildJobs.sh"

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
# It needs LLVM with ld.lld (its toolchain file, run alone, tells whether they are there) and mtools: without them it
# is skipped.
KERNEL_DIR="$ROOT_DIR/x86_64_smp_kernel"
if cmake -P "$KERNEL_DIR/cmake/toolchain.cmake" >/dev/null 2>&1 && command -v mcopy >/dev/null; then
  "$KERNEL_DIR/scripts/run64.sh" -n
else
  echo "x86_64_smp_kernel SKIPPED, not checked: install LLVM, lld and mtools to build it (brew install llvm lld mtools / apt install clang lld llvm mtools)"
fi
