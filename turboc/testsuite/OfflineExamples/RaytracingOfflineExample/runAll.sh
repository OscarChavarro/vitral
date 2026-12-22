#!/bin/sh
# Renders every MIT scene (.ray) to a .png image on this folder (.ppm when
# PNG export is not available, e.g. without WITH_PNG), forwarding
# extra options (e.g. --width 0 --height 0, the viewport of each scene) to the
# raytracer
set -e

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
SCENE_DIR="../../../../etc/geometry/mitscenes"
OUTPUT_DIR="."
cd "$SCRIPT_DIR"

# A scene (the operand), an output file or --help asks for a single run; the
# other options (--parallel, --no-save, --mesh-acceleration,
# --indirect-illumination...) are passed to every scene of the batch
single_run=false
expects_value=false
for arg in "$@"; do
    if [ "$expects_value" = true ]; then
        expects_value=false
        continue
    fi
    case "$arg" in
        --output|-o|--output=*|--help|-h|--print-configuration) single_run=true ;;
        --mesh-acceleration|--indirect-illumination|--reference|--width|--height) expects_value=true ;;
        -*) ;;
        *) single_run=true ;;
    esac
done
if [ "$single_run" = true ]; then
    exec sh ./run.sh "$@"
fi

found=0
for scene_file in "$SCENE_DIR"/*.ray; do
    [ -f "$scene_file" ] || continue
    found=1
    base_name=`basename "$scene_file" .ray`
    output_file="$OUTPUT_DIR/$base_name.png"

    echo "Rendering $scene_file -> $output_file"
    sh ./run.sh "$@" --output "$output_file" "$scene_file"
done

if [ "$found" -eq 0 ]; then
    echo "No se encontraron escenas .ray en $SCENE_DIR" >&2
    exit 1
fi
