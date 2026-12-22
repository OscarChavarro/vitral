#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "$0")" && pwd)"
cd "${script_dir}"

# Built (incrementally) in the shared tree cpp/build, with the one vitral_base
"${script_dir}/../../../scripts/buildSharedTarget.sh" --quiet Rasterizer2DExample

./build/Rasterizer2DExample --mode polygon --output output2.png
