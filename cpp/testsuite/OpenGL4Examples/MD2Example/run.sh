#!/usr/bin/env bash
# Usage: ./run.sh [model.md2] [--events file] [--commands file]
#                 [--connect host:port] [--select elementName type]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  MD2Example ./build/MD2Example "$@"
