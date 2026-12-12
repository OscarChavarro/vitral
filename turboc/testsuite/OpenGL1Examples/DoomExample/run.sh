#!/bin/sh
# Usage: ./run.sh [--map NAME] [--sky FLAT] [--sky-texture NAME] [--select PATH]
#                 [--select-type TYPE] [--commands FILE] [--requests FILE]
#                 [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
#                 [FILE.wad]
# (./run.sh --help lists the options)
# Without a WAD file, it shows etc/wad/doom.wad: VITRAL has no WAD files, copy
# yours to etc/wad.
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
DEFAULT_WAD="$SCRIPT_DIR/../../../../etc/wad/doom.wad"

# A WAD file was given if there is an operand (an argument that is neither an
# option nor the value of one; everything after -- is an operand). The program
# runs from this folder: its path is made absolute.
HAS_WAD=0
# --help and --print-configuration need no WAD file
ONLY_PRINTS=0
SKIP=0
ENDED=0
for ARGUMENT in "$@"; do
    if [ "$SKIP" -eq 1 ]; then
        SKIP=0
        continue
    fi
    if [ "$ENDED" -eq 0 ]; then
        case "$ARGUMENT" in
            --map|--sky|--sky-texture|--select|--select-type|--commands|--requests|-display|-geometry|-title) SKIP=1; continue ;;
            -h|--help|--print-configuration) ONLY_PRINTS=1; continue ;;
            --) ENDED=1; continue ;;
            -*) continue ;;
        esac
    fi
    if [ "$HAS_WAD" -eq 0 ]; then HAS_WAD=1; WAD="$ARGUMENT"; fi
done

if [ "$HAS_WAD" -eq 1 ]; then
    if [ ! -f "$WAD" ]; then
        echo "WAD file not found: $WAD" >&2
        echo "Usage: ./run.sh [options] [FILE.wad] (./run.sh --help lists the options)" >&2
        exit 1
    fi
    WAD_DIR=`dirname "$WAD"`
    WAD_DIR=`cd "$WAD_DIR" && pwd`
    WAD_PATH="$WAD_DIR/`basename "$WAD"`"
    # The arguments again, with the absolute path of the WAD file
    SKIP=0
    ENDED=0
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
        if [ "$ENDED" -eq 0 ]; then
            case "$ARGUMENT" in
                --map|--sky|--sky-texture|--select|--select-type|--commands|--requests|-display|-geometry|-title)
                    SKIP=1; set -- "$@" "$ARGUMENT"; continue ;;
                --) ENDED=1; set -- "$@" "$ARGUMENT"; continue ;;
                -*) set -- "$@" "$ARGUMENT"; continue ;;
            esac
        fi
        if [ "$REPLACED" -eq 0 ]; then
            REPLACED=1
            set -- "$@" "$WAD_PATH"
        else
            set -- "$@" "$ARGUMENT"
        fi
    done
fi

if [ "$HAS_WAD" -eq 0 ] && [ "$ONLY_PRINTS" -eq 0 ] && [ ! -f "$DEFAULT_WAD" ]; then
    cat >&2 <<END
Default WAD file not found: etc/wad/doom.wad
VITRAL does not include WAD files. Either copy yours to the etc/wad folder
of the repository (as doom.wad), or pass its path as the first parameter:

    ./run.sh [--map NAME] [--sky FLAT] [--sky-texture NAME] /path/to/file.wad

For example, with Freedoom:  ./run.sh --map E1M1 ~/wads/freedoom1.wad
END
    exit 1
fi

exec sh "$SCRIPT_DIR/../../../scripts/runTestsuiteProgram.sh" "$SCRIPT_DIR" \
  DoomExample ./build/DoomExample "$@"
