#!/usr/bin/env bash
# Usage: ./run.sh [--events FILE] [--commands FILE] [--connect HOST:PORT]
#                 [--select NAME TYPE] [-geometry WxH+X+Y] [-title TEXT]
#                 [-display NAME] [-iconic] [MODEL.md2]
# (./run.sh --help lists the options)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  MD2Example ./build/MD2Example "$@"
