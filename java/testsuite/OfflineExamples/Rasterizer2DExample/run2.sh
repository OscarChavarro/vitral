#!/usr/bin/env bash
set -eu
# Options given here go after the defaults of this drawing, so they win
gradle -q run -PrunMainClass=Rasterizer2DExample --args="--mode polygon --output output2.png $*"
