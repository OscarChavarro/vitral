#!/usr/bin/env bash
# Usage: ./run.sh   (./run.sh --help lists the options)
RUN_ARGS=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:Tools:SpriteFontGenerator:runMain -PrunMainClass=SpriteFontGenerator \
  ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
