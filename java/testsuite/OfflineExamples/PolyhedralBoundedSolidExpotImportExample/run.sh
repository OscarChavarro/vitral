#!/usr/bin/env bash
# Run from: java/testsuite/OfflineExamples/PolyhedralBoundedSolidExpotImportExample
# Usage: ./run.sh --model {moon-motif,bowl}   (./run.sh --help lists the options)
# The program resolves output/ relative to CWD, so always execute from here.
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
JAVA_ROOT="$(cd "$SCRIPT_DIR/../../.." && pwd)"

# Gradle receives all the arguments of the program in a single property.
RUN_ARGS=""
for argument in "$@"; do
  RUN_ARGS="${RUN_ARGS:+${RUN_ARGS}|}${argument}"
done

cd "$JAVA_ROOT" || exit 1

gradle --quiet \
    :testsuite:OfflineExamples:PolyhedralBoundedSolidExpotImportExample:runMain \
    -PrunMainClass=PolyhedralBoundedSolidExportImportExample \
    -PrunJvmArgs="-Duser.dir=$SCRIPT_DIR" \
    ${RUN_ARGS:+-PrunArgs="$RUN_ARGS"}
