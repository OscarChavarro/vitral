#!/usr/bin/env bash
# The arguments are the options of the program (./run.sh --help lists them)
RUN_ARGS=""
for argument in "$@"; do
  RUN_ARGS="${RUN_ARGS:+${RUN_ARGS}|}${argument}"
done
gradle --quiet :testsuite:Jogl4Examples:PolyhedralBoundedSolidExample:runMain \
  -PrunMainClass=PolyhedralBoundedSolidExample \
  -PrunJvmArgs='--add-exports=java.desktop/sun.awt=ALL-UNNAMED|--add-opens=java.desktop/sun.awt=ALL-UNNAMED' \
  ${RUN_ARGS:+-PrunArgs="$RUN_ARGS"}
