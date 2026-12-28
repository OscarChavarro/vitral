#!/usr/bin/env bash
# Renders every MIT scene of etc/geometry/mitscenes with each indirect
# illumination scheme, serially and in parallel, and compares every image
# with its golden image in goldenImages/<scheme>/<scene>.png, pixel by pixel.
#
# Usage: checkGoldenImages.sh [--update] [--no-build] [--jobs N] [SCENE...]
#   --update  render the golden images again (in parallel) instead of
#             comparing; review them before committing them
#   --no-build  use the program as it is, without bringing it up to date
#   --jobs N  serial renders run at the same time (default: a third of the CPUs)
#   SCENE     names of scenes without .ray (default: all of them)
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${script_dir}"
program="./build/RaytracingOfflineExample"
scene_dir="../../../../etc/geometry/mitscenes"
golden_dir="goldenImages"
schemes=(constantAmbient none)

update=false
build=true
jobs=$(( $(nproc 2>/dev/null || echo 3) / 3 ))
[[ "${jobs}" -gt 0 ]] || jobs=1 # 0 is "without a limit" for xargs
scenes=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --update) update=true ;;
    --no-build) build=false ;;
    --jobs) shift; jobs="$1" ;;
    -h|--help) sed -n '2,12p' "${script_dir}/$(basename "$0")" | sed 's/^# \{0,1\}//'; exit 0 ;;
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
# Up to date with the sources: an old program would be checked otherwise
if [[ "${build}" == true ]]; then
  "${script_dir}/../../../scripts/buildSharedTarget.sh" --quiet RaytracingOfflineExample
fi
if [[ ! -x "${program}" ]]; then
  echo "Build ${program} first (cpp/scripts/compile.sh)" >&2
  exit 1
fi

log_dir="$(mktemp -d)"
trap 'rm -rf "${log_dir}"' EXIT

if [[ "${update}" == true ]]; then
  for scheme in "${schemes[@]}"; do
    mkdir -p "${golden_dir}/${scheme}"
    for scene in "${scenes[@]}"; do
      echo "Golden ${scheme}/${scene}"
      "${program}" --parallel --indirect-illumination "${scheme}" \
        --output "${golden_dir}/${scheme}/${scene}.png" "${scene_dir}/${scene}.ray" > /dev/null
    done
  done
  exit 0
fi

# One line per run: "<mode> <scheme> <scene>"; serial runs go at the same
# time (one thread each), parallel runs one after the other (all threads)
runs=()
for scheme in "${schemes[@]}"; do
  for scene in "${scenes[@]}"; do
    runs+=("serial ${scheme} ${scene}")
  done
done
check() {
  local mode="$1" scheme="$2" scene="$3"
  if [[ ! -f "${GOLDEN_DIR}/${scheme}/${scene}.png" ]]; then
    echo "FAIL ${mode} ${scheme} ${scene}: it has no golden image, make it with --update ${scene}"
    return
  fi
  local flags=()
  [[ "${mode}" == parallel ]] && flags+=(--parallel)
  local log="${LOG_DIR}/${mode}-${scheme}-${scene}.log"
  if "${PROGRAM}" "${flags[@]}" --no-save --indirect-illumination "${scheme}" \
      --reference "${GOLDEN_DIR}/${scheme}/${scene}.png" "${SCENE_DIR}/${scene}.ray" > "${log}" 2>&1; then
    echo "PASS ${mode} ${scheme} ${scene}"
  else
    echo "FAIL ${mode} ${scheme} ${scene}: $(grep -h '^Reference\|rror' "${log}" | tail -1)"
  fi
}
export -f check
export PROGRAM="${program}" SCENE_DIR="${scene_dir}" GOLDEN_DIR="${golden_dir}" LOG_DIR="${log_dir}"

results="${log_dir}/results.txt"
printf '%s\n' "${runs[@]}" | xargs -P "${jobs}" -L 1 bash -c 'check "$0" "$1" "$2"' > "${results}" &
serial_pid=$!
for scheme in "${schemes[@]}"; do
  for scene in "${scenes[@]}"; do
    check parallel "${scheme}" "${scene}" >> "${results}.parallel"
  done
done
wait "${serial_pid}"
cat "${results}.parallel" >> "${results}"

sort -k2,2 -k3,3 -k1,1 "${results}"
total=$(wc -l < "${results}")
failed=$(grep -c '^FAIL' "${results}" || true)
echo "${total} renders, $(( total - failed )) pass, ${failed} fail"
[[ "${failed}" -eq 0 ]]
