#!/usr/bin/env bash
# Usage: ./run.sh [--tangible-server URL] [-geometry WxH+X+Y] [-title TEXT]
#                 [-display NAME] [-iconic] FILE
# (./run.sh --help lists the options), as ./run.sh ../../../../etc/geometry/cow.obj
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  SolidTextureExample ./build/SolidTextureExample "$@"
