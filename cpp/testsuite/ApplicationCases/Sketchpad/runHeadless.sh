#!/usr/bin/env bash
# Sketchpad without a window: scripts, images and AI agents.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  SketchpadHeadless ./build/SketchpadHeadless "$@"
