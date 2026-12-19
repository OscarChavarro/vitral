#!/usr/bin/env bash
# Builds FluidSynth (LGPL 2.1) as the WebAssembly module of WaveTableMidiOutput, with native/fluidsynth/waveTable.c as the
# way in, and puts it in the folder of a host that serves it at /wasm/fluidsynth/ (WaveTableMidiOutput.MODULE_URL).
#
#   bash typescript/webgl/scripts/buildFluidSynth.sh <folder of the host>
#
# The sources of FluidSynth and the Emscripten SDK (1.6 GB) are downloaded to a temporary folder, which is deleted at
# the end, or kept in FLUIDSYNTH_WORK_DIR for the next time. It needs git, cmake, python3 and node.
set -euo pipefail

FLUIDSYNTH_VERSION=v2.6.4
EMSDK_VERSION=7.0.5

if [ $# -ne 1 ]; then
  echo "usage: $0 <folder of the host>" >&2
  exit 2
fi
mkdir -p "$1"
TARGET_DIR="$(cd "$1" && pwd)"
WEBGL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [ -n "${FLUIDSYNTH_WORK_DIR:-}" ]; then
  WORK_DIR="$FLUIDSYNTH_WORK_DIR"
  mkdir -p "$WORK_DIR"
else
  WORK_DIR="$(mktemp -d)"
  trap 'rm -rf "$WORK_DIR"' EXIT
fi

if [ ! -d "$WORK_DIR/fluidsynth" ]; then
  git clone --depth 1 --branch "$FLUIDSYNTH_VERSION" https://github.com/FluidSynth/fluidsynth.git "$WORK_DIR/fluidsynth"
  git -C "$WORK_DIR/fluidsynth" submodule update --init --depth 1 gcem
fi
if [ ! -d "$WORK_DIR/emsdk" ]; then
  git clone --depth 1 https://github.com/emscripten-core/emsdk.git "$WORK_DIR/emsdk"
  "$WORK_DIR/emsdk/emsdk" install "$EMSDK_VERSION"
  "$WORK_DIR/emsdk/emsdk" activate "$EMSDK_VERSION"
fi
source "$WORK_DIR/emsdk/emsdk_env.sh"

OFF_OPTIONS=()
for option in threads openmp native-dls signalsmith libsndfile alsa aufile dbus ipv6 jack ladspa midishare network oss \
  sdl3 pulseaudio pipewire readline systemd; do
  OFF_OPTIONS+=("-Denable-$option=off")
done
emcmake cmake -S "$WORK_DIR/fluidsynth" -B "$WORK_DIR/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=off \
  "${OFF_OPTIONS[@]}"
cmake --build "$WORK_DIR/build" --target libfluidsynth -j"$(nproc)"

emcc -c -O3 -Wall -Werror -I"$WORK_DIR/fluidsynth/include" -I"$WORK_DIR/build/include" \
  "$WEBGL_DIR/native/fluidsynth/waveTable.c" -o "$WORK_DIR/waveTable.o"
em++ -O3 "$WORK_DIR/waveTable.o" "$WORK_DIR/build/src/libfluidsynth.a" -o "$TARGET_DIR/fluidsynth.js" \
  -sMODULARIZE=1 -sEXPORT_NAME=FluidSynthModule -sENVIRONMENT=web,worker -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1 \
  -sINITIAL_MEMORY=33554432 -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAP16,HEAPF64
cp "$WORK_DIR/fluidsynth/LICENSE" "$TARGET_DIR/LICENSE"
cat > "$TARGET_DIR/README.md" <<EOF
FluidSynth $FLUIDSYNTH_VERSION (https://github.com/FluidSynth/fluidsynth, LGPL 2.1, see LICENSE) built with Emscripten
$EMSDK_VERSION by \`typescript/webgl/scripts/buildFluidSynth.sh\` of Vitral, with its
\`typescript/webgl/native/fluidsynth/waveTable.c\`. Run that script to build it again, also with another version of
FluidSynth.
EOF
ls -l "$TARGET_DIR"
