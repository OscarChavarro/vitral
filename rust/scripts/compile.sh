#!/usr/bin/env bash
# Builds the Rust port, checks its format and its safety, and runs its tests.
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."

echo "== Safety: no unsafe code, foreign functions nor external crates"
# The compiler rejects unsafe code; this finds an attempt to allow it
if grep -rnE '\bunsafe\b|extern "C"|no_mangle|#\[link|allow\(unsafe_code' --include='*.rs' base \
    | grep -v 'forbid(unsafe_code)'; then
  echo "Forbidden code found" >&2
  exit 1
fi
if grep -q '^source = ' Cargo.lock 2>/dev/null; then
  echo "Cargo.lock has external crates" >&2
  exit 1
fi

echo "== Format"
cargo fmt --check

echo "== Build and lints"
cargo clippy --all-targets -- -D warnings

echo "== Tests"
./scripts/runTests.sh
