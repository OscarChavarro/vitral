#!/usr/bin/env bash
# Sketchpad on the simulated CRT, in a window of Vulkan 1.4.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$SCRIPT_DIR/../../Vulkan14Examples/moltenVkDriver.sh"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  SketchpadVulkan14 ./build/SketchpadVulkan14 "$@"
