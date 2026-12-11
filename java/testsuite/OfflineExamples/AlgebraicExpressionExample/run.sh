#!/usr/bin/env bash
# The words of the expression are the operands; one that starts with '-' and
# is not a number needs "--" before it (./run.sh -- -x + 1)
if [[ $# -gt 0 ]]; then
  gradle --quiet :testsuite:OfflineExamples:AlgebraicExpressionExample:runMain -PrunMainClass=AlgebraicExpressionExample \
    --args="$*"
else
  gradle --quiet :testsuite:OfflineExamples:AlgebraicExpressionExample:runMain -PrunMainClass=AlgebraicExpressionExample
fi
