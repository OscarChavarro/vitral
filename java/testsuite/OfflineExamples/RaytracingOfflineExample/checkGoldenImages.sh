#!/usr/bin/env bash
# Renders every MIT scene of etc/geometry/mitscenes with each indirect
# illumination scheme, serially and in parallel, and compares every image
# with the golden image of the C++ port,
# cpp/testsuite/OfflineExamples/RaytracingOfflineExample/goldenImages/<scheme>/<scene>.png,
# pixel by pixel. The Java port has no golden images of its own: it must give
# the images of the C++ port.
#
# Usage: checkGoldenImages.sh [--jobs N] [--threads N] [SCENE...]
#   --jobs N     serial renders run at the same time (default: a third of the CPUs)
#   --threads N  threads of the parallel renders (default: all the CPUs)
#   SCENE        names of scenes without .ray (default: all of them)
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
java_dir="$(cd "${script_dir}/../../.." && pwd)"
cd "${script_dir}"
scene_dir="../../../../etc/geometry/mitscenes"
golden_dir="../../../../cpp/testsuite/OfflineExamples/RaytracingOfflineExample/goldenImages"
schemes=(constantAmbient none)

jobs=$(( $(nproc 2>/dev/null || echo 3) / 3 ))
[[ "${jobs}" -gt 0 ]] || jobs=1 # 0 is "without a limit" for xargs
threads=""
scenes=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --jobs) shift; jobs="$1" ;;
    --threads) shift; threads="$1" ;;
    -h|--help) sed -n '2,13p' "${script_dir}/$(basename "$0")" | sed 's/^# \{0,1\}//'; exit 0 ;;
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
class_path="$("${gradle_cmd[@]}" :testsuite:OfflineExamples:RaytracingOfflineExample:printRuntimeClasspath | tail -1)"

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
  local flags=()
  local jvm_flags=(-Xmx2g)
  if [[ "${mode}" == parallel ]]; then
    flags+=(--parallel)
    [[ -n "${THREADS}" ]] && jvm_flags+=("-XX:ActiveProcessorCount=${THREADS}")
  else
    jvm_flags+=(-XX:+UseSerialGC -XX:ActiveProcessorCount=1)
  fi
  local log="${LOG_DIR}/${mode}-${scheme}-${scene}.log"
  if java "${jvm_flags[@]}" -cp "${CLASS_PATH}" RaytracerSimple "${flags[@]}" --no-save \
      --indirect-illumination "${scheme}" --reference "${GOLDEN_DIR}/${scheme}/${scene}.png" \
      "${SCENE_DIR}/${scene}.ray" > "${log}" 2>&1; then
    echo "PASS ${mode} ${scheme} ${scene}"
  else
    echo "FAIL ${mode} ${scheme} ${scene}: $(grep -h '^Reference\|rror' "${log}" | tail -1)"
  fi
}
export -f check
export CLASS_PATH="${class_path}" THREADS="${threads}" SCENE_DIR="${scene_dir}" GOLDEN_DIR="${golden_dir}" \
  LOG_DIR="${log_dir}"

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
