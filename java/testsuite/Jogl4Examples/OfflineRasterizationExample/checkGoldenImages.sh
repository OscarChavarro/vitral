#!/usr/bin/env bash
# Rasterizes every MIT scene of etc/geometry/mitscenes with the JOGL 4
# renderers, with each indirect illumination scheme, and compares every image
# with the golden image of the C++ port,
# cpp/testsuite/OpenGL4Examples/OfflineRasterizationExample/goldenImages/<scheme>/<scene>.png.
# The Java port has no golden images of its own.
#
# Usage: checkGoldenImages.sh [--jobs N] [--tolerance LEVELS] [--tolerated-pixels COUNT] [SCENE...]
#   --jobs N     renders that run at the same time (default: 8)
#   --tolerance  largest difference of a color channel that passes (default:
#                2, since drivers round differently)
#   --tolerated-pixels  pixels of an image that may differ by more than the
#                tolerance (default: 10: the two ports round some silhouette
#                and coincident-face pixels differently)
#   SCENE        names of scenes without .ray (default: all of them)
# Without a display it runs under xvfb-run, when there is one.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
java_dir="$(cd "${script_dir}/../../.." && pwd)"
cd "${script_dir}"
scene_dir="../../../../etc/geometry/mitscenes"
golden_dir="../../../../cpp/testsuite/OpenGL4Examples/OfflineRasterizationExample/goldenImages"
schemes=(constantAmbient none)

jobs=8
tolerance=2
tolerated_pixels=10
scenes=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --jobs) shift; jobs="$1" ;;
    --tolerance) shift; tolerance="$1" ;;
    --tolerated-pixels) shift; tolerated_pixels="$1" ;;
    -h|--help) sed -n '2,16p' "${script_dir}/$(basename "$0")" | sed 's/^# \{0,1\}//'; exit 0 ;;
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
if [[ ! -d "${golden_dir}" ]]; then
  echo "The golden images of the C++ port are missing: ${golden_dir}" >&2
  exit 1
fi

# Built once by Gradle, then started without it
if [[ -x "${java_dir}/gradlew" ]]; then
  gradle_cmd=("${java_dir}/gradlew" "--quiet" "-p" "${java_dir}")
else
  gradle_cmd=("gradle" "--quiet" "-p" "${java_dir}")
fi
class_path="$("${gradle_cmd[@]}" :testsuite:Jogl4Examples:OfflineRasterizationExample:printRuntimeClasspath \
  | tail -1)"

launcher=()
if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]] && command -v xvfb-run > /dev/null; then
  launcher=(xvfb-run -a)
fi

log_dir="$(mktemp -d)"
trap 'rm -rf "${log_dir}"' EXIT

render() {
  local scheme="$1" scene="$2"
  local log="${LOG_DIR}/${scheme}-${scene}.log"
  # shellcheck disable=SC2086
  if ${LAUNCHER} java --add-exports=java.desktop/sun.awt=ALL-UNNAMED --add-opens=java.desktop/sun.awt=ALL-UNNAMED \
      -cp "${CLASS_PATH}" OfflineRasterizationExample --no-save \
      --reference "${GOLDEN_DIR}/${scheme}/${scene}.png" --tolerance "${TOLERANCE}" \
      --tolerated-pixels "${TOLERATED_PIXELS}" \
      --indirect-illumination "${scheme}" "${SCENE_DIR}/${scene}.ray" > "${log}" 2>&1; then
    echo "PASS ${scheme} ${scene}"
  else
    echo "FAIL ${scheme} ${scene}: $(grep -h '^Reference\|rror\|unavailable\|display' "${log}" | tail -1)"
  fi
}
export -f render
export CLASS_PATH="${class_path}" SCENE_DIR="${scene_dir}" GOLDEN_DIR="${golden_dir}" LOG_DIR="${log_dir}"
export TOLERANCE="${tolerance}" TOLERATED_PIXELS="${tolerated_pixels}" LAUNCHER="${launcher[*]}"

runs=()
for scheme in "${schemes[@]}"; do
  for scene in "${scenes[@]}"; do
    runs+=("${scheme} ${scene}")
  done
done

results="${log_dir}/results.txt"
printf '%s\n' "${runs[@]}" | xargs -P "${jobs}" -L 1 bash -c 'render "$0" "$1"' > "${results}"
sort -k2,2 -k3,3 "${results}"
total=$(wc -l < "${results}")
failed=$(grep -c '^FAIL' "${results}" || true)
echo "${total} renders, $(( total - failed )) pass, ${failed} fail"
[[ "${failed}" -eq 0 ]]
