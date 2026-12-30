#!/usr/bin/env bash
# Runs the unit tests, in parallel. The arguments go to `cargo test`: the name of a
# test class or of a case runs only what contains it.
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
cargo test --quiet "$@"
