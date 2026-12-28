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
# Up to date with the sources: an old program would be checked otherwise
../../../scripts/buildSharedTarget.sh --quiet VulkanWhittedRaytracer || exit 2
[ -x "$PROGRAM" ] || { echo "Not built: $PROGRAM" >&2; exit 2; }

SCENES=(../../../../etc/geometry/mitscenes/*.ray)
PAIRS="$(mktemp)"
trap 'rm -f "$PAIRS"' EXIT

for mode in "${MODES[@]}"; do
    case "$mode" in
        rtx) OPTIONS=(--method rtx) ;;
        gpu-compute) OPTIONS=(--method gpu-compute) ;;
        double) OPTIONS=(--method gpu-compute --double-precision) ;;
        polygonal) OPTIONS=(--method gpu-compute --polygonal) ;;
    esac
    mkdir -p "output/$mode"
    rm -f "output/$mode"/part*.log "output/$mode"/*-{gpu,cpu}.png # A failed scene has no image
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
    for scene in "${SCENES[@]}"; do
        name="$(basename "$scene" .ray)"
        echo "$mode/$name output/$mode/$name-gpu.png output/$mode/$name-cpu.png" >> "$PAIRS"
    done
done

SIMILARITY=(../../../../scripts/imageSimilarity.py)
[ "$FREEZE" = 0 ] || SIMILARITY+=(--freeze)
"${SIMILARITY[@]}" "$THRESHOLDS" < "$PAIRS"
