#!/usr/bin/env bash
# Usage: ./run.sh [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
# (./run.sh --help lists the options)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  CameraExample ./build/CameraExample "$@"
