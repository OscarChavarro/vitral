#!/usr/bin/env bash
# Usage: ./runServer.sh [--port N]   (./runServer.sh --help lists the options)
RUN_ARGS=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:DistributedExamples:RaytracingDistributedExample:runMain \
  -PrunMainClass=RaytracerDistributedServer -PrunJvmArgs='-Xms300m|-Xmx300m' ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
