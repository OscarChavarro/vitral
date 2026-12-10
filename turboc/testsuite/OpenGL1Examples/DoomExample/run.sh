#!/bin/sh
# Usage: ./run.sh [file.wad] [--map name] [--sky flat] [--sky-texture name]
# Without a WAD file, it shows etc/wad/doom.wad: VITRAL has no WAD files, copy
# yours to etc/wad.
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
DEFAULT_WAD="$SCRIPT_DIR/../../../../etc/wad/doom.wad"

# A WAD file was given if there is a positional argument (one that is not the
# value of an option). The program runs from this folder: its path is made
# absolute.
HAS_WAD=0
SKIP=0
for ARGUMENT in "$@"; do
    if [ "$SKIP" -eq 1 ]; then
        SKIP=0
        continue
    fi
    case "$ARGUMENT" in
        --map|--sky|--sky-texture) SKIP=1 ;;
        --*) ;;
        *) if [ "$HAS_WAD" -eq 0 ]; then HAS_WAD=1; WAD="$ARGUMENT"; fi ;;
    esac
done

if [ "$HAS_WAD" -eq 1 ]; then
    if [ ! -f "$WAD" ]; then
        echo "WAD file not found: $WAD" >&2
        echo "Usage: ./run.sh [file.wad] [--map name] [--sky flat] [--sky-texture name]" >&2
        exit 1
    fi
    WAD_DIR=`dirname "$WAD"`
    WAD_DIR=`cd "$WAD_DIR" && pwd`
    WAD_PATH="$WAD_DIR/`basename "$WAD"`"
    # The arguments again, with the absolute path of the WAD file
    SKIP=0
    FIRST=1
    REPLACED=0
    for ARGUMENT in "$@"; do
        if [ "$FIRST" -eq 1 ]; then
            set --
            FIRST=0
        fi
        if [ "$SKIP" -eq 1 ]; then
            SKIP=0
            set -- "$@" "$ARGUMENT"
            continue
        fi
        case "$ARGUMENT" in
            --map|--sky|--sky-texture) SKIP=1; set -- "$@" "$ARGUMENT" ;;
            --*) set -- "$@" "$ARGUMENT" ;;
            *)
                if [ "$REPLACED" -eq 0 ]; then
                    REPLACED=1
                    set -- "$@" "$WAD_PATH"
                else
                    set -- "$@" "$ARGUMENT"
                fi
                ;;
        esac
    done
fi

if [ "$HAS_WAD" -eq 0 ] && [ ! -f "$DEFAULT_WAD" ]; then
    cat >&2 <<END
Default WAD file not found: etc/wad/doom.wad
VITRAL does not include WAD files. Either copy yours to the etc/wad folder
of the repository (as doom.wad), or pass its path as the first parameter:

    ./run.sh /path/to/file.wad [--map name] [--sky flat] [--sky-texture name]

For example, with Freedoom:  ./run.sh ~/wads/freedoom1.wad --map E1M1
END
    exit 1
fi

exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  DoomExample ./build/DoomExample "$@"
