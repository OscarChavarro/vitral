#!/usr/bin/env bash
# Usage: ./run.sh [options] [SCENE.ray]   (./run.sh --help lists the options)
# The servers of etc/localhost4cpus.txt must be running (./runServer.sh --port N)
RUN_ARGS=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:DistributedExamples:RaytracingDistributedExample:runMain -PrunMainClass=RaytracerDistributed \
  -PrunJvmArgs='-Xms300m|-Xmx300m' ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
