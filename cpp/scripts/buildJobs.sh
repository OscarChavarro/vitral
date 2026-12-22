#!/usr/bin/env bash
# Sourced by the build scripts: JOBS is the number of build jobs, one per
# logical CPU of the system: nproc (Linux, GNU coreutils), getconf (POSIX,
# also macOS) or sysctl (macOS, BSD); 1 when none of them answers with a
# positive number. A JOBS already set in the environment wins.
if [[ ! "${JOBS:-}" =~ ^[1-9][0-9]*$ ]]; then
    JOBS=""
    for COUNT_COMMAND in "nproc" "getconf _NPROCESSORS_ONLN" \
                         "sysctl -n hw.logicalcpu" "sysctl -n hw.ncpu"; do
        if command -v "${COUNT_COMMAND%% *}" >/dev/null 2>&1; then
            JOBS="$($COUNT_COMMAND 2>/dev/null || true)"
            if [[ "$JOBS" =~ ^[1-9][0-9]*$ ]]; then
                break
            fi
        fi
        JOBS=""
    done
    JOBS="${JOBS:-1}"
fi
