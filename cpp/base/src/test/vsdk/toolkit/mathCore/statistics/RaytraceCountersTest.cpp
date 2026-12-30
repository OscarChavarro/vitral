#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/statistics/RaytraceCounters.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"

namespace {

class RaytraceCountersTest : public ::testing::Test {
  protected:
    bool previousEnabled = false;

    void SetUp() override { previousEnabled = RaytraceStatistics::isEnabled(); }
    void TearDown() override { RaytraceStatistics::setEnabled(previousEnabled); }
};

std::vector<long long> values(const RaytraceCounters &counters) {
    return {
        counters.getPrimaryRays(), counters.getShadowRays(), counters.getReflectionRays(),
        counters.getSceneTraversals(), counters.getObjectIntersectionTests(),
        counters.getInstanceLevelTraversals(), counters.getInstanceLevelNodeVisits(),
        counters.getInstanceLevelEntryTests(), counters.getPrimitiveLevelTraversals(),
        counters.getPrimitiveLevelNodeVisits(), counters.getPrimitiveLevelPrimitiveTests()};
}

/// Records a different amount of each kind of event
void recordEverything(RaytraceCounters &counters) {
    for ( int i = 0; i < 5; i++ ) {
        if ( i < 1 ) counters.recordPrimaryRay();
        if ( i < 2 ) counters.recordShadowRay();
        if ( i < 3 ) counters.recordReflectionRay();
        if ( i < 4 ) counters.recordSceneTraversal();
        counters.recordObjectIntersectionTest();
    }
    counters.recordInstanceLevelTraversal(10, 20);
    counters.recordInstanceLevelTraversal(100, 200);
    counters.recordPrimitiveLevelTraversal(30, 40);
    counters.recordPrimitiveLevelTraversal(300, 400);
    counters.recordPrimitiveLevelTraversal(3000, 4000);
}

TEST_F(RaytraceCountersTest, given_enabledStatistics_when_recorded_then_eachCounterHasItsEvents) {
    // 1. Arrange
    RaytraceCounters counters;
    RaytraceStatistics::setEnabled(true);

    // Action
    recordEverything(counters);

    // Assert
    EXPECT_EQ(values(counters), (std::vector<long long>{1, 2, 3, 4, 5, 2, 110, 220, 3, 3330, 4440}));
}

TEST_F(RaytraceCountersTest, given_disabledStatistics_when_recorded_then_nothingIsCounted) {
    // 1. Arrange
    RaytraceCounters counters;
    RaytraceStatistics::setEnabled(false);

    // Action
    recordEverything(counters);

    // Assert
    EXPECT_EQ(values(counters), std::vector<long long>(11, 0));
}

TEST_F(RaytraceCountersTest, given_usedCounters_when_cleared_then_allAreZero) {
    // 1. Arrange
    RaytraceCounters counters;
    RaytraceStatistics::setEnabled(true);
    recordEverything(counters);

    // Action
    counters.clear();

    // Assert
    EXPECT_EQ(values(counters), std::vector<long long>(11, 0));
}

}
