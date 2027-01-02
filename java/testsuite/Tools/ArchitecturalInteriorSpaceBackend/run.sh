#!/usr/bin/env bash
# Usage: ./run.sh [options]   (./run.sh --help lists them)
# The program runs from this folder: give absolute paths, or paths relative to it.
set -euo pipefail

cd "$(dirname -- "${BASH_SOURCE[0]}")"
RUN_ARGS=$(IFS='|'; echo "$*")
exec gradle --quiet :testsuite:Tools:ArchitecturalInteriorSpaceBackend:runMain \
  -PrunMainClass=interiors.server.ArchitecturalInteriorSpaceBackend ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
