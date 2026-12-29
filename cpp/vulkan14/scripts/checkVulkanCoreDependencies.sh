#!/usr/bin/env bash
# Checks that the core of vitral_vulkan14 does not depend on its ray tracing
# packages. The ray tracing packages may use the
# core, never the other way around, so they can become a separate library.
#
#   1. Package include graph: which vulkan14 packages each package includes.
#   2. Sources: core files that include a ray tracing package or name a
#      function the ray tracing objects define (catches inline code in
#      headers that no object compiles).
#   3. Objects: undefined symbols of core objects defined by ray tracing
#      objects (link time dependencies that no include shows, such as the
#      trampolines of the extension entry points).
#   4. Link: the core objects alone form a shared library with no undefined
#      symbols (against vitral_base and the Vulkan loader).
#
# usage: cpp/vulkan14/scripts/checkVulkanCoreDependencies.sh [build directory]
#   default build directory: cpp/build (the shared one)
#   Steps 3 and 4 need a build and GNU nm / ld
#   (Linux); steps 1 and 2 only read the sources.
#
# Exit status: 0 when the core is independent, 1 otherwise.
set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODULE_HOME="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${1:-${MODULE_HOME}/../build}"
MODULE_DIR="${MODULE_HOME}/src/main/vsdk/toolkit/render/vulkan14"
OBJECT_DIR="${BUILD_DIR}/vulkan14/CMakeFiles/vitral_vulkan14.dir/src/main/vsdk/toolkit/render/vulkan14"
# The one libvitral_base.so of Vitral, in the build folder of its module
BASE_LIBRARY="${MODULE_HOME}/../base/build/libvitral_base.so"
RAY_TRACING_PACKAGES="rayTracing bottomLevelAccelerationStructure topLevelAccelerationStructure computeRayTracing session preparedScene simpleRaytracer simpleRaymarcher galerkin"

WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

isRayTracing() {
  local p
  for p in ${RAY_TRACING_PACKAGES}; do
    [[ "$1" == "${p}" ]] && return 0
  done
  return 1
}

packages="$(cd "${MODULE_DIR}" && ls -d */ | tr -d / | sort)"
corePackages=""
for p in ${packages}; do
  isRayTracing "${p}" || corePackages="${corePackages} ${p}"
done

sourcesOf() {
  find "${MODULE_DIR}/$1" -type f \( -name '*.h' -o -name '*.cpp' -o -name '*.txx' \)
}

result=0

echo "1. Package include graph (* = ray tracing package)"
for p in ${packages}; do
  mark=" "
  isRayTracing "${p}" && mark="*"
  used="$(sourcesOf "${p}" | xargs grep -ohE '#include "vsdk/toolkit/render/vulkan14/[A-Za-z]+/' \
    | sed -E 's|.*/vulkan14/([A-Za-z]+)/|\1|' | sort -u | grep -vx "${p}" | tr '\n' ' ')"
  printf ' %s %-34s -> %s\n' "${mark}" "${p}" "${used:--}"
done

echo
echo "2. Core sources that include or call ray tracing code"
violations=0
for p in ${corePackages}; do
  for r in ${RAY_TRACING_PACKAGES}; do
    hits="$(sourcesOf "${p}" | xargs grep -nH "#include \"vsdk/toolkit/render/vulkan14/${r}/" 2>/dev/null)"
    if [[ -n "${hits}" ]]; then
      echo "${hits}" | sed "s|${MODULE_DIR}/|   |"
      violations=$((violations + 1))
    fi
  done
done

haveObjects=0
if [[ -d "${OBJECT_DIR}" ]]; then
  haveObjects=1
  : > "${WORK_DIR}/rtDefined"
  : > "${WORK_DIR}/coreObjects"
  for p in ${packages}; do
    [[ -d "${OBJECT_DIR}/${p}" ]] || continue
    if isRayTracing "${p}"; then
      find "${OBJECT_DIR}/${p}" -name '*.o' -exec nm --defined-only --extern-only {} + \
        | awk 'NF == 3 && $2 ~ /[TDBRVW]/ { print $3 }' >> "${WORK_DIR}/rtDefined"
    else
      find "${OBJECT_DIR}/${p}" -name '*.o' >> "${WORK_DIR}/coreObjects"
    fi
  done
  sort -u -o "${WORK_DIR}/rtDefined" "${WORK_DIR}/rtDefined"
  # C entry points the ray tracing objects define (vk* trampolines), searched
  # by name in the core sources
  grep -E '^vk[A-Za-z0-9]+$' "${WORK_DIR}/rtDefined" > "${WORK_DIR}/rtEntryPoints"
  if [[ -s "${WORK_DIR}/rtEntryPoints" ]]; then
    for p in ${corePackages}; do
      hits="$(sourcesOf "${p}" | xargs grep -nHwF -f "${WORK_DIR}/rtEntryPoints" 2>/dev/null)"
      if [[ -n "${hits}" ]]; then
        echo "${hits}" | sed "s|${MODULE_DIR}/|   |" | cut -c1-150
        violations=$((violations + 1))
      fi
    done
  fi
fi
if [[ ${violations} -eq 0 ]]; then
  echo "   none"
else
  result=1
fi

echo
if [[ ${haveObjects} -eq 0 ]]; then
  echo "3, 4. Skipped: no objects in ${OBJECT_DIR} (scripts/compile.sh)"
  exit ${result}
fi

echo "3. Core object symbols resolved by ray tracing objects"
found=0
while read -r object; do
  needed="$(nm --undefined-only "${object}" | awk '{ print $NF }' | sort -u \
    | comm -12 - "${WORK_DIR}/rtDefined")"
  if [[ -n "${needed}" ]]; then
    echo "   ${object#${OBJECT_DIR}/}:"
    echo "${needed}" | c++filt | sed 's/^/     /'
    found=1
  fi
done < "${WORK_DIR}/coreObjects"
if [[ ${found} -eq 0 ]]; then
  echo "   none"
else
  result=1
fi

echo
echo "4. Link of the core objects alone (no undefined symbols)"
count="$(wc -l < "${WORK_DIR}/coreObjects")"
# Objects before the libraries: with --as-needed (the default on some
# distributions) a library given first is dropped.
if c++ -shared -Wl,--no-undefined -o "${WORK_DIR}/libcore.so" \
    @"${WORK_DIR}/coreObjects" "${BASE_LIBRARY}" -lvulkan \
    2> "${WORK_DIR}/link.log"; then
  echo "   OK (${count} objects)"
else
  grep -E 'undefined reference' "${WORK_DIR}/link.log" | sed -E 's/.*undefined reference to/   undefined:/' \
    | sort -u | head -20
  result=1
fi

echo
if [[ ${result} -eq 0 ]]; then
  echo "PASS: the core does not depend on the ray tracing packages"
else
  echo "FAIL: the core depends on the ray tracing packages"
fi
exit ${result}
