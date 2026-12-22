#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "$0")" && pwd)"
cd "${script_dir}"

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
  gradle :testsuite:OfflineExamples:RaytracingOfflineExample:runMain \
    -PrunMainClass=RaytracerSimple \
    -PrunJvmArgs='-Xms300m|-Xmx300m' \
    --args="$*"
else
  # runMain (JavaExec) uses projectDir as working directory.
  # These scene files include assets using ../../../../etc/... paths.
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
    gradle :testsuite:OfflineExamples:RaytracingOfflineExample:runMain \
      -PrunMainClass=RaytracerSimple \
      -PrunJvmArgs='-Xms300m|-Xmx300m' \
      --args="$* --output ${output_file} ${scene_file}"
  done
fi
