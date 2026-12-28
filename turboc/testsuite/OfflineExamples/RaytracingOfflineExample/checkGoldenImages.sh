#!/usr/bin/env bash
# Renders every MIT scene of etc/geometry/mitscenes with each indirect
# illumination scheme, serially and in parallel, and compares every image
# with the golden image of the cpp port, pixel by pixel:
# cpp/testsuite/OfflineExamples/RaytracingOfflineExample/goldenImages/<scheme>/<scene>.png
#
# Usage: checkGoldenImages.sh [--jobs N] [SCENE...]
#   --no-build  use the existing executable
#   --jobs N  serial renders run at the same time (default: a third of the CPUs)
#   SCENE     names of scenes without .ray (default: all of them)
#
# Turbo C++ port notes: the port has no golden images of its own (nor an
# --update mode): its images must be those of the cpp port. The images take
# the viewport of each scene (--width 0 --height 0, as the cpp port), not the
# 320x240 default of this port. Reading the PNG golden images needs a build
# with PNG (WITH_PNG, the default of scripts/compile.sh); this is a host
# script, for the platforms that have the cpp tree, bash and GNU xargs.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${script_dir}"
program="./build/RaytracingOfflineExample"
scene_dir="../../../../etc/geometry/mitscenes"
golden_dir="../../../../cpp/testsuite/OfflineExamples/RaytracingOfflineExample/goldenImages"
schemes=(constantAmbient none)

jobs=$(( $(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 3) / 3 ))
[[ "${jobs}" -gt 0 ]] || jobs=1
build=true
scenes=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-build) build=false ;;
    --jobs) shift; jobs="$1" ;;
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
if [[ "${build}" == true ]]; then
  "${script_dir}/../../../scripts/compileWithMake.sh" WITH_JPEG=1 WITH_PNG=1
fi
if [[ ! -x "${program}" ]]; then
  echo "Build ${program} first (turboc/scripts/compile.sh)" >&2
  exit 1
fi
if [[ ! -d "${golden_dir}" ]]; then
  echo "No golden images of the cpp port in ${golden_dir}" >&2
  exit 1
fi

log_dir="$(mktemp -d)"
trap 'rm -rf "${log_dir}"' EXIT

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
    echo "FAIL ${mode} ${scheme} ${scene}: it has no golden image, make it in the C++ port with --update ${scene}"
    return
  fi
  local flags=(--width 0 --height 0)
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
