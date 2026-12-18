#!/usr/bin/env bash
args=$(IFS='|'; echo "$*")
gradle --quiet :testsuite:OfflineExamples:SoundPlayerExample:runMain -PrunMainClass=SoundPlayerExample "-PrunArgs=$args"
