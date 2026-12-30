#!/usr/bin/env bash
# Publishes the resources of etc/ that the page uses: the GLSL shaders
set -euo pipefail

PROJECT_FOLDER="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ETC_FOLDER="$PROJECT_FOLDER/../../../../etc"

rm -rf "$PROJECT_FOLDER/public/etc"
mkdir -p "$PROJECT_FOLDER/public/etc"
cp -a "$ETC_FOLDER/glslShaders" "$PROJECT_FOLDER/public/etc/glslShaders"
