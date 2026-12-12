#!/usr/bin/env bash
# Usage: ./run.sh [--map NAME] [--sky FLAT] [--sky-texture NAME] [-geometry WxH+X+Y]
#                 [--select PATH] [--select-type TYPE] [--commands FILE] [--requests FILE]
#                 [-title TEXT] [-display NAME] [-iconic] [FILE.wad]
# (./run.sh --help lists the options)
# Without a WAD file, it shows etc/wad/doom.wad: VITRAL has no WAD files, copy yours to etc/wad.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEFAULT_WAD="$SCRIPT_DIR/../../../../etc/wad/doom.wad"

# A WAD file was given if there is an operand (an argument that is neither an
# option nor the value of one; everything after -- is an operand).
HAS_WAD=0
# --help and --print-configuration need no WAD file
ONLY_PRINTS=0
ARGS=("$@")
i=0
while [ "$i" -lt "${#ARGS[@]}" ]; do
    case "${ARGS[$i]}" in
        --map|--sky|--sky-texture|--select|--select-type|--commands|--requests|-display|-geometry|-title) i=$((i + 2)) ;;
        -h|--help|--print-configuration) ONLY_PRINTS=1; i=$((i + 1)) ;;
        --) i=$((i + 1)); [ "$i" -lt "${#ARGS[@]}" ] && HAS_WAD=1; break ;;
        -*) i=$((i + 1)) ;;
        *) HAS_WAD=1; break ;;
    esac
done

if [ "$HAS_WAD" -eq 1 ]; then
    WAD="${ARGS[$i]}"
    if [ ! -f "$WAD" ]; then
        echo "WAD file not found: $WAD" >&2
        echo "Usage: ./run.sh [options] [FILE.wad] (./run.sh --help lists the options)" >&2
        exit 1
    fi
    # The program runs from this folder: make the path absolute.
    ARGS[$i]="$(cd "$(dirname "$WAD")" && pwd)/$(basename "$WAD")"
    set -- "${ARGS[@]}"
fi

if [ "$HAS_WAD" -eq 0 ] && [ "$ONLY_PRINTS" -eq 0 ] && [ ! -f "$DEFAULT_WAD" ]; then
    cat >&2 <<EOF
Default WAD file not found: etc/wad/doom.wad
VITRAL does not include WAD files. Either copy yours to the etc/wad folder
of the repository (as doom.wad), or pass its path as the first parameter:

    ./run.sh [--map NAME] [--sky FLAT] [--sky-texture NAME] /path/to/file.wad

For example, with Freedoom:  ./run.sh --map E1M1 ~/wads/freedoom1.wad
EOF
    exit 1
fi

exec "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  DoomExample ./build/DoomExample "$@"
