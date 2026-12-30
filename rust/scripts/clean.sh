#!/usr/bin/env bash
# Removes what the build writes.
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
rm -rf build
