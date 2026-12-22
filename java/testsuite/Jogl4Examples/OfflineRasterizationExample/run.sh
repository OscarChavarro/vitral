#!/usr/bin/env bash
# The arguments are the options of the program (./run.sh --help lists them).
# Without a display, run it under xvfb-run -a.
RUN_ARGS=""
for argument in "$@"; do
  RUN_ARGS="${RUN_ARGS:+${RUN_ARGS}|}${argument}"
done
gradle --quiet :testsuite:Jogl4Examples:OfflineRasterizationExample:runMain \
  -PrunMainClass=OfflineRasterizationExample \
  ${RUN_ARGS:+-PrunArgs="$RUN_ARGS"}
