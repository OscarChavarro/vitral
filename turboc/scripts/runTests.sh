#!/bin/sh
# Builds and runs the unit tests of the base library (base/src/test), with
# GNU make only (the CMake build does not build them). Each test class
# (XTest.cpp) is a program of its own (see vsdk/toolkit/VitralTest.h) that
# returns non-zero when a case fails; it runs from base/src/test, so the
# relative paths to ../../../../etc of the tests hold. The output of each
# program goes to base/src/test/build/<test>.log.
#
# The base library is built first (as compileWithMake.sh does, without the
# examples and the GUI libraries). Then, by default, every program is built
# and they run in parallel, one per CPU.
#
# Usage: runTests.sh [--slow] [--remove] [test ...] [make arguments]
#   --slow    also runs the slow cases (Java's @Tag("slow"), gradle
#             :base:slowTest; see VITRAL_SLOW_TEST() in VitralTest.h)
#   --remove  builds, runs and removes each program in turn, for disks that
#             cannot hold all of them (about 300 programs of 8 MB each with
#             gcc 2.7.2, i.e. the 2 GB disk of the Debian 1.1 node)
#   test      runs only these tests, by path below base/src/test (i.e.
#             java/lang/StringTest) or by name (StringTest)
#   make arguments, i.e. CXX=clang++ or WITH_POSIX_THREADS=1, are the ones
#   of compileWithMake.sh (see legacy.mk)
# Exits with 1 when a test fails or does not build.

ROOT_DIR=`dirname "$0"`
ROOT_DIR=`cd "$ROOT_DIR/.." && pwd`
cd "$ROOT_DIR"

SLOW=
REMOVE=
SELECTED=
MAKE_ARGUMENTS=
for argument in "$@"; do
    case "$argument" in
        --slow) SLOW=1 ;;
        --remove) REMOVE=1 ;;
        -*|*=*) MAKE_ARGUMENTS="$MAKE_ARGUMENTS $argument" ;;
        *) SELECTED="$SELECTED $argument" ;;
    esac
done

. "$ROOT_DIR/scripts/legacyMakeSettings.sh"

echo "=== Building the base library with $MAKE_COMMAND:$FEATURES$MAKE_ARGUMENTS"
if (cd base && $MAKE_COMMAND -j "$JOBS" $FEATURES $MAKE_ARGUMENTS); then
    :
else
    echo "*** The base library does not build"
    exit 1
fi

cd base/src/test
ALL_TESTS=`$MAKE_COMMAND -s list`
TESTS=
if [ -z "$SELECTED" ]; then
    TESTS="$ALL_TESTS"
else
    for name in $SELECTED; do
        found=
        for test in $ALL_TESTS; do
            case "$test" in
                "$name"|*/"$name") TESTS="$TESTS $test"; found=1 ;;
            esac
        done
        if [ -z "$found" ]; then
            echo "*** No test $name in base/src/test/Makefile"
            exit 1
        fi
    done
fi
if [ -n "$SLOW" ]; then
    VITRAL_SLOW_TESTS=1
    export VITRAL_SLOW_TESTS
fi

# Runs build/<test> and keeps its output and its exit status
runTest()
{
    if ./build/$1 > build/$1.log 2>&1; then
        echo 0 > build/$1.status
    else
        echo 1 > build/$1.status
    fi
}

passed=0
failed=0
FAILED_TESTS=
# Counts the result of a test, with the end of its output when it fails
report()
{
    if [ -f build/$1.status ] && [ "`cat build/$1.status`" = 0 ]; then
        passed=`expr $passed + 1`
    else
        failed=`expr $failed + 1`
        FAILED_TESTS="$FAILED_TESTS $1"
        if [ -f build/$1.log ]; then
            echo "*** $1 FAILED:"
            tail -5 build/$1.log
        else
            echo "*** $1 does not build"
        fi
    fi
}

for test in $TESTS; do
    rm -f build/$test.status build/$test.log
done

if [ -n "$REMOVE" ]; then
    for test in $TESTS; do
        echo "=== $test"
        if $MAKE_COMMAND $FEATURES $MAKE_ARGUMENTS build/$test > build.log 2>&1; then
            runTest $test
            rm -f build/$test
        else
            grep -i "error\|undefined" build.log | head -5
        fi
        report $test
    done
    rm -f build.log
else
    PROGRAMS=
    for test in $TESTS; do
        PROGRAMS="$PROGRAMS build/$test"
    done
    echo "=== Building the test programs"
    # -k: a program that does not build is reported as a failure, the
    # others still run
    $MAKE_COMMAND -k -j "$JOBS" $FEATURES $MAKE_ARGUMENTS $PROGRAMS
    echo "=== Running the test programs, $JOBS at a time"
    # One lane per CPU, each one running every JOBS-th program in turn (a
    # Bourne shell has no "wait -n" to start one when another ends)
    lane=0
    while [ "$lane" -lt "$JOBS" ]; do
        (
            index=0
            for test in $TESTS; do
                if [ "`expr $index % $JOBS`" = "$lane" ] && [ -f build/$test ]; then
                    runTest $test
                fi
                index=`expr $index + 1`
            done
        ) &
        lane=`expr $lane + 1`
    done
    wait
    for test in $TESTS; do
        report $test
    done
fi

echo "=== Tests: $passed passed, $failed failed"
if [ "$failed" -ne 0 ]; then
    echo "=== Failed:$FAILED_TESTS"
    exit 1
fi
exit 0
