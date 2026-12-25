#!/usr/bin/env bash
# Renders every scene of etc/geometry/mitscenes with this program and with the
# raytracer of the CPU, and checks that the images differ no more than what
# scripts/similarityThresholds.txt allows to each scene and mode.
#
# usage: scripts/checkSimilarity.sh [--freeze] [rtx|gpu-compute|double|polygonal]...
#   without modes: all of them. rtx is skipped where the device lacks it.
#   --freeze writes the thresholds from this run: only after looking at the
#   images, because it accepts whatever they have.
# The images stay in output/<mode>: <scene>-gpu.png, -cpu.png, -difference.png
#
# Exit status: 0 when every scene is within its thresholds.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

PROGRAM=build/VulkanWhittedRaytracer
THRESHOLDS=scripts/similarityThresholds.txt
PROCESSES=3   # Per mode: the CPU images already use every core
FREEZE=0
MODES=()
for argument in "$@"; do
    case "$argument" in
        --freeze) FREEZE=1 ;;
        rtx|gpu-compute|double|polygonal) MODES+=("$argument") ;;
        *) echo "Unknown argument: $argument" >&2; exit 2 ;;
    esac
done
[ ${#MODES[@]} -gt 0 ] || MODES=(rtx gpu-compute double polygonal)
[ -x "$PROGRAM" ] || { echo "Not built: $PROGRAM" >&2; exit 2; }

SCENES=(../../../../etc/geometry/mitscenes/*.ray)
RESULTS="$(mktemp)"
trap 'rm -f "$RESULTS"' EXIT

for mode in "${MODES[@]}"; do
    case "$mode" in
        rtx) OPTIONS=(--method rtx) ;;
        gpu-compute) OPTIONS=(--method gpu-compute) ;;
        double) OPTIONS=(--method gpu-compute --double-precision) ;;
        polygonal) OPTIONS=(--method gpu-compute --polygonal) ;;
    esac
    mkdir -p "output/$mode"
    rm -f "output/$mode"/part*.log
    for ((k = 0; k < PROCESSES; k++)); do
        PART=()
        for ((i = k; i < ${#SCENES[@]}; i += PROCESSES)); do PART+=("${SCENES[$i]}"); done
        "$PROGRAM" "${OPTIONS[@]}" --compare "output/$mode" "${PART[@]}" > "output/$mode/part$k.log" 2>&1 &
    done
    wait
    if [ "$mode" = rtx ] && ! grep -q "method rtx" output/rtx/part0.log; then
        echo "rtx: skipped, no device with ray tracing"
        continue
    fi
    # mode scene maximum over1 over8
    sed -n 's/^\([^ :]*\): maximum \([0-9]*\),.*over 1: \([0-9.]*\) %, over 8: \([0-9.]*\) %.*/\1 \2 \3 \4/p' \
        "output/$mode"/part*.log | sort | sed "s/^/$mode /" >> "$RESULTS"
    for scene in "${SCENES[@]}"; do
        name="$(basename "$scene" .ray)"
        grep -q "^$mode $name " "$RESULTS" || echo "$mode $name missing" >> "$RESULTS"
    done
done

if [ "$FREEZE" = 1 ]; then
    KEPT="$(mktemp)"
    [ -f "$THRESHOLDS" ] && grep -v '^#' "$THRESHOLDS" > "$KEPT"
    {
        echo "# mode scene, and the most pixels, in %, that may differ from the CPU by more"
        echo "# than 1/255 and than 8/255. Written by checkSimilarity.sh --freeze: twice what"
        echo "# was measured, plus 0.002 % (some isolated pixels change with the driver)"
        {
            while read -r mode scene rest; do
                grep -q "^$mode $scene " "$RESULTS" || echo "$mode $scene $rest"
            done < "$KEPT"
            awk '$3 != "missing" { printf "%s %s %.4f %.4f\n", $1, $2, 2 * $4 + 0.002, 2 * $5 + 0.002 }' "$RESULTS" |
                awk '{ for (i = 3; i <= 4; i++) if ($i > 100) $i = "100.0000"; print }'
        } | sort
    } > "$THRESHOLDS.new" && mv "$THRESHOLDS.new" "$THRESHOLDS"
    rm -f "$KEPT"
fi

awk 'NR == FNR { if ($1 !~ /^#/) { limit1[$1 " " $2] = $3; limit8[$1 " " $2] = $4 } next }
    { key = $1 " " $2; total++
      if ($3 == "missing") { print key ": not rendered"; failed++ }
      else if (!(key in limit1)) { print key ": without thresholds"; failed++ }
      else if ($4 > limit1[key] || $5 > limit8[key]) {
          print key ": over 1: " $4 " % (at most " limit1[key] "), over 8: " $5 " % (at most " limit8[key] ")"; failed++ } }
    END { print total - failed " of " total " images within their thresholds"; exit failed > 0 }' "$THRESHOLDS" "$RESULTS"
