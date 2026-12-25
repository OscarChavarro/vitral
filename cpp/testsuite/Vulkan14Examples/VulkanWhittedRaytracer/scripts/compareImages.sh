#!/usr/bin/env bash
# Puts side by side, for each scene and mode, the image of the CPU (A), that of
# Vulkan (B) and their difference as a heat map: black where both are equal,
# then blue, cyan, yellow and red as the distance between the colors grows.
#
# usage: scripts/compareImages.sh [TARGET_DIR]
#   Reads output/<mode>/<scene>-{cpu,gpu}.png: run scripts/checkSimilarity.sh
#   before. Writes TARGET_DIR/<mode>/<scene>.png (default /tmp/deltas) and
#   TARGET_DIR/summary.txt. DIFF_GAMMA (2.2) lifts the small differences.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

TARGET_DIR="${1:-/tmp/deltas}"
export TARGET_DIR DIFF_GAMMA="${DIFF_GAMMA:-2.2}"
if command -v magick > /dev/null; then
    export CONVERT="magick" COMPARE="magick compare"
elif command -v convert > /dev/null; then
    export CONVERT="convert" COMPARE="compare"
else
    echo "ImageMagick is needed" >&2
    exit 2
fi
export WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

$CONVERT \( -size 1x64 gradient:black-blue \) \( -size 1x64 gradient:blue-cyan \) \
    \( -size 1x64 gradient:cyan-yellow \) \( -size 1x64 gradient:yellow-red \) \
    -append -rotate -90 "$WORK/heat.png"

compareImage() {
    set -euo pipefail
    local a="$1" b="${1%-cpu.png}-gpu.png" scene mode count
    scene="$(basename "$a" -cpu.png)"
    mode="$(basename "$(dirname "$a")")"
    mkdir -p "$TARGET_DIR/$mode"
    $CONVERT "$a" "$b" -alpha off -compose difference -composite -grayscale RMS \
        -gamma "$DIFF_GAMMA" "$WORK/heat.png" -clut "$WORK/$mode-$scene.png"
    $CONVERT "$a" "$b" "$WORK/$mode-$scene.png" -alpha off +append "$TARGET_DIR/$mode/$scene.png"
    count="$($COMPARE -metric AE "$a" "$b" null: 2>&1 || true)"
    echo "$mode/$scene.png: ${count%% *} different pixels" > "$WORK/$mode-$scene.txt"
}
export -f compareImage

shopt -s nullglob
IMAGES=(output/{rtx,gpu-compute,double,polygonal}/*-cpu.png)
[ ${#IMAGES[@]} -gt 0 ] || { echo "No images: run scripts/checkSimilarity.sh first" >&2; exit 2; }
mkdir -p "$TARGET_DIR"
printf '%s\0' "${IMAGES[@]}" | MAGICK_THREAD_LIMIT=1 xargs -0 -P 16 -n 1 bash -c 'compareImage "$0"'
cat "$WORK"/*.txt | sort > "$TARGET_DIR/summary.txt"
echo "${#IMAGES[@]} comparisons in $TARGET_DIR"
