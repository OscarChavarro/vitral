#!/usr/bin/env bash
# Usage: ./run.sh [model.md2] [--events file] [--commands file]
#                 [--connect host:port] [--select elementName type]
RUN_ARGS=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:Jogl4Examples:MD2Example:runMain \
  -PrunMainClass=Md2MeshExample \
  -PrunJvmArgs='-Xms300m|-Xmx300m|--add-exports=java.desktop/sun.awt=ALL-UNNAMED|--add-opens=java.desktop/sun.awt=ALL-UNNAMED' \
  ${RUN_ARGS:+"-PrunArgs=${RUN_ARGS}"}
