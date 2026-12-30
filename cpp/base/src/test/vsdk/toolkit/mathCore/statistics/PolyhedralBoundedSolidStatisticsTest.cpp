#include <cstdio>
#include <cstdlib>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/System.h"
#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"

/**
The statistics are enabled by the system property `vsdk.polyhedral.stats`, read
only once per process. Java loads its own copy of the class in each test; here
each test runs in its own process: a "threadsafe" death test, which starts the
program again, sets the property and leaves with the status 0 when what it
finds is right.
*/

namespace {

typedef PolyhedralBoundedSolidStatistics Statistics;

void repeat(int times, void (*record)()) {
    for ( int i = 0; i < times; i++ ) {
        record();
    }
}

/// Records a different amount of each kind of event
void recordEverything() {
    repeat(1, Statistics::recordLmevCall);
    repeat(2, Statistics::recordLkevCall);
    repeat(3, Statistics::recordLkefCall);
    repeat(4, Statistics::recordLmefCall);
    repeat(5, Statistics::recordLkemrCall);
    repeat(6, Statistics::recordLmekrCall);
    repeat(7, Statistics::recordLringmvCall);
    // 1 union, 2 intersection, 3 subtract; any other one only counts as a call
    for ( int operation : {1, 2, 2, 3, 3, 3, 99} ) {
        Statistics::recordSetOpCall(operation);
    }
    repeat(8, Statistics::recordSplitCall);
    repeat(9, Statistics::recordSplitNoNullEdgesCase);
    Statistics::recordSplitProducedSolids(10, 0);
    Statistics::recordSplitProducedSolids(1, 12);
    repeat(13, Statistics::recordJoinCall);
    repeat(14, Statistics::recordJoinIncompleteCase);
    repeat(15, Statistics::recordHe1EqualsHe2Case);
    repeat(16, Statistics::recordInvalidHalfEdgeInputCase);
    repeat(17, Statistics::recordConsistencyWarningCase);
    repeat(18, Statistics::recordOperationFailureCase);
}

std::string summary() {
    testing::internal::CaptureStdout();
    Statistics::printSummary();
    std::fflush(stdout);
    return testing::internal::GetCapturedStdout();
}

/// The text of `printSummary`, with 22 counters from the total to the failures
std::string summaryOf(bool enabled, const int (&counts)[22]) {
    static const char *const LABELS[22] = {
        "  Euler ops total", "    lmev", "    lkev", "    lkef", "    lmef", "    lkemr", "    lmekr",
        "    lringmv", "  Boolean setOp calls", "    union", "    intersection", "    subtract",
        "  Slicing split calls", "    no-null-edges fast-path", "    produced above solids",
        "    produced below solids", "  Join calls", "  Join incomplete cases",
        "  Borderline he1 == he2 cases", "  Invalid half-edge inputs", "  Consistency warnings",
        "  Operation failure cases"};
    std::string text = std::string("PolyhedralBoundedSolid statistics (enabled=") +
        (enabled ? "true" : "false") + "):\n";
    for ( int i = 0; i < 22; i++ ) {
        text += std::string(LABELS[i]) + ": " + std::to_string(counts[i]) + "\n";
    }
    return text;
}

const int ZEROS[22] = {};
const int RECORDED[22] = {28, 1, 2, 3, 4, 5, 6, 7, 7, 1, 2, 3, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18};

[[noreturn]] void leave(bool right, const std::string &found) {
    std::fprintf(stderr, "%s\n", found.c_str());
    std::exit(right ? 0 : 1);
}

[[noreturn]] void recordAndLeave() {
    java::System::setProperty("vsdk.polyhedral.stats", "true");
    recordEverything();
    const std::string found = summary();
    leave(Statistics::isEnabled() && found == summaryOf(true, RECORDED) &&
        Statistics::getSetOpCalls() == 7 && Statistics::getJoinIncompleteCases() == 14 &&
        Statistics::getHe1EqualsHe2Cases() == 15 && Statistics::getInvalidHalfEdgeInputCases() == 16 &&
        Statistics::getConsistencyWarningCases() == 17 && Statistics::getOperationFailureCases() == 18,
        found);
}

[[noreturn]] void recordInStateAndLeave(bool enabled) {
    java::System::setProperty("vsdk.polyhedral.stats", enabled ? "true" : "false");
    recordEverything();
    Statistics::reset();
    const std::string found = summary();
    leave(Statistics::isEnabled() == enabled && found == summaryOf(enabled, ZEROS), found);
}

class PolyhedralBoundedSolidStatisticsTest : public ::testing::Test {
  protected:
    std::string previousStyle;

    void SetUp() override {
        previousStyle = GTEST_FLAG_GET(death_test_style);
        GTEST_FLAG_SET(death_test_style, "threadsafe");
    }
    void TearDown() override { GTEST_FLAG_SET(death_test_style, previousStyle); }
};

TEST_F(PolyhedralBoundedSolidStatisticsTest, given_enabledStatistics_when_recorded_then_summaryHasEveryCounter) {
    EXPECT_EXIT(recordAndLeave(), ::testing::ExitedWithCode(0), "");
}

TEST_F(PolyhedralBoundedSolidStatisticsTest, given_resetOrDisabledStatistics_when_read_then_everyCounterIsZero) {
    EXPECT_EXIT(recordInStateAndLeave(true), ::testing::ExitedWithCode(0), "");
    EXPECT_EXIT(recordInStateAndLeave(false), ::testing::ExitedWithCode(0), "");
}

}
