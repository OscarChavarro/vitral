#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "$0")" && pwd)"
cd "${script_dir}"

# Built (incrementally) in the shared tree cpp/build, with the one vitral_base
"${script_dir}/../../../scripts/buildSharedTarget.sh" --quiet RaytracingOfflineExample

# A scene (the operand), an output file or --help asks for a single run; the
# other options (--parallel, --no-save, --mesh-acceleration...) are passed to
# every scene of the batch.
single_run=false
expects_value=false
for arg in "$@"; do
  if [[ "${expects_value}" == true ]]; then
    expects_value=false
    continue
  fi
  case "${arg}" in
    --output|-o|--output=*|--help|-h|--print-configuration) single_run=true ;;
    --mesh-acceleration|--indirect-illumination|--reference) expects_value=true ;;
    -*) ;;
    *) single_run=true ;;
  esac
done

if [[ "${single_run}" == true ]]; then
  ./build/RaytracingOfflineExample "$@"
else
  scene_dir="../../../../etc/geometry/mitscenes"
  output_dir="."
  shopt -s nullglob
  ray_files=( "${scene_dir}"/*.ray )
  shopt -u nullglob

  if [[ ${#ray_files[@]} -eq 0 ]]; then
    echo "No se encontraron escenas .ray en ${scene_dir}" >&2
    exit 1
  fi

  for scene_file in "${ray_files[@]}"; do
    base_name="$(basename "${scene_file}" .ray)"
    # .png; the example writes .ppm when PNG export is not available
    output_file="${output_dir}/${base_name}.png"

    echo "Rendering ${scene_file} -> ${output_file}"
    ./build/RaytracingOfflineExample "$@" --output "${output_file}" "${scene_file}"
  done
fi
