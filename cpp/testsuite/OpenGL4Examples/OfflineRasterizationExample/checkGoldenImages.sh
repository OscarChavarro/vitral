#!/usr/bin/env bash
# Rasterizes every MIT scene of etc/geometry/mitscenes with the OpenGL 4
# renderers, with each indirect illumination scheme, and compares every image
# with its golden image in goldenImages/<scheme>/<scene>.png.
#
# Usage: checkGoldenImages.sh [--update] [--jobs N] [--tolerance LEVELS] [--tolerated-pixels COUNT] [SCENE...]
#   --update     render the golden images again instead of comparing; review
#                them before committing them
#   --jobs N     renders that run at the same time (default: 8)
#   --tolerance  largest difference of a color channel that passes (default:
#                2, since drivers round differently)
#   --tolerated-pixels  pixels of an image that may differ by more than the
#                tolerance (default: 0)
#   SCENE        names of scenes without .ray (default: all of them)
# Without a display it runs under xvfb-run, when there is one.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${script_dir}"
program="./build/OfflineRasterizationExample"
scene_dir="../../../../etc/geometry/mitscenes"
golden_dir="goldenImages"
schemes=(constantAmbient none)

update=false
jobs=8
tolerance=2
tolerated_pixels=0
scenes=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --update) update=true ;;
    --jobs) shift; jobs="$1" ;;
    --tolerance) shift; tolerance="$1" ;;
    --tolerated-pixels) shift; tolerated_pixels="$1" ;;
    -h|--help) sed -n '2,15p' "${script_dir}/$(basename "$0")" | sed 's/^# \{0,1\}//'; exit 0 ;;
    -*) echo "Unknown option $1" >&2; exit 1 ;;
    *) scenes+=("$1") ;;
  esac
  shift
done
if [[ ${#scenes[@]} -eq 0 ]]; then
  for file in "${scene_dir}"/*.ray; do
    scenes+=("$(basename "${file}" .ray)")
  done
fi
if [[ ! -x "${program}" ]]; then
  echo "Build ${program} first (cpp/scripts/compile.sh)" >&2
  exit 1
fi

launcher=()
if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]] && command -v xvfb-run > /dev/null; then
  launcher=(xvfb-run -a)
fi

log_dir="$(mktemp -d)"
trap 'rm -rf "${log_dir}"' EXIT

render() {
  local mode="$1" scheme="$2" scene="$3"
  local log="${LOG_DIR}/${scheme}-${scene}.log"
  local flags=(--no-save --reference "${GOLDEN_DIR}/${scheme}/${scene}.png" --tolerance "${TOLERANCE}"
    --tolerated-pixels "${TOLERATED_PIXELS}")
  [[ "${mode}" == update ]] && flags=(--output "${GOLDEN_DIR}/${scheme}/${scene}.png")
  # shellcheck disable=SC2086
  if ${LAUNCHER} "${PROGRAM}" "${flags[@]}" --indirect-illumination "${scheme}" \
      "${SCENE_DIR}/${scene}.ray" > "${log}" 2>&1; then
    echo "PASS ${scheme} ${scene}"
  else
    echo "FAIL ${scheme} ${scene}: $(grep -h '^Reference\|rror\|unavailable\|display' "${log}" | tail -1)"
  fi
}
export -f render
export PROGRAM="${program}" SCENE_DIR="${scene_dir}" GOLDEN_DIR="${golden_dir}" LOG_DIR="${log_dir}"
export TOLERANCE="${tolerance}" TOLERATED_PIXELS="${tolerated_pixels}" LAUNCHER="${launcher[*]}"

mode=check
if [[ "${update}" == true ]]; then
  mode=update
  for scheme in "${schemes[@]}"; do
    mkdir -p "${golden_dir}/${scheme}"
  done
fi
runs=()
for scheme in "${schemes[@]}"; do
  for scene in "${scenes[@]}"; do
    runs+=("${mode} ${scheme} ${scene}")
  done
done

results="${log_dir}/results.txt"
printf '%s\n' "${runs[@]}" | xargs -P "${jobs}" -L 1 bash -c 'render "$0" "$1" "$2"' > "${results}"
sort -k2,2 -k3,3 "${results}"
total=$(wc -l < "${results}")
failed=$(grep -c '^FAIL' "${results}" || true)
echo "${total} renders, $(( total - failed )) pass, ${failed} fail"
[[ "${failed}" -eq 0 ]]
