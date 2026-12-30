#!/usr/bin/env bash
# Compiles every port by running, one by one, the scripts/compile.sh of each
# one (scripts/compileWithMake.sh for turboc). A failing port does not stop the
# others; the exit status is non zero if any of them failed.
set -uo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORTS=(cpp turboc java typescript rust)
FAILED=()

for port in "${PORTS[@]}"; do
    port_dir="$ROOT_DIR/$port"
    script="./scripts/compile.sh"
    if [[ "$port" == turboc ]]; then
        script="./scripts/compileWithMake.sh"
    fi

    if [[ ! -f "$port_dir/$script" ]]; then
        echo "compile.sh: $port has no $script, skipping" >&2
        FAILED+=("$port")
        continue
    fi

    echo "=== Compiling $port ($script)"
    if ! (cd "$port_dir" && bash "$script"); then
        echo "compile.sh: compiling $port failed" >&2
        FAILED+=("$port")
    fi
done

if [[ ${#FAILED[@]} -gt 0 ]]; then
    echo "compile.sh: failed ports: ${FAILED[*]}" >&2
    exit 1
fi
echo "=== All ports compiled"
