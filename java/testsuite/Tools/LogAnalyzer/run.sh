#!/usr/bin/env bash
# Usage: ./run.sh LOGFILE...   (./run.sh --help lists the options)
# The program runs from this folder: give absolute paths, or paths relative to it.
RUN_ARGS=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:Tools:LogAnalyzer:runMain -PrunMainClass=LogAnalyzer \
  ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
