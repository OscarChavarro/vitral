#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/statistics/GeometryStatistics.h"

namespace {

struct Counter {
    const char *name;
    void (GeometryStatistics::*increment)();
    long (GeometryStatistics::*value)() const;
};

const Counter COUNTERS[] = {
#define COUNTER(name) {#name, &GeometryStatistics::increment##name, &GeometryStatistics::get##name}
    COUNTER(RaySphereTests), COUNTER(RaySphereTestsSucceeded),
    COUNTER(RayBoxTests), COUNTER(RayBoxTestsSucceeded),
    COUNTER(RayBlobTests), COUNTER(RayBlobTestsSucceeded),
    COUNTER(RayPlaneTests), COUNTER(RayPlaneTestsSucceeded),
    COUNTER(RayTriangleTests), COUNTER(RayTriangleTestsSucceeded),
    COUNTER(RayQuadricTests), COUNTER(RayQuadricTestsSucceeded),
    COUNTER(RayPolyTests), COUNTER(RayPolyTestsSucceeded),
    COUNTER(RayBicubicTests), COUNTER(RayBicubicTestsSucceeded),
    COUNTER(RayHtFieldTests), COUNTER(RayHtFieldTestsSucceeded),
    COUNTER(BoundingRegionTests), COUNTER(BoundingRegionTestsSucceeded),
    COUNTER(ClippingRegionTests), COUNTER(ClippingRegionTestsSucceeded)
#undef COUNTER
};

const int COUNTER_COUNT = sizeof(COUNTERS) / sizeof(COUNTERS[0]);

/**
Increments the counter i (i + 1) * times times, so each one has a different
value.
*/
GeometryStatistics distinctValues(int times) {
    GeometryStatistics statistics;
    for ( int i = 0; i < COUNTER_COUNT; i++ ) {
        for ( int j = 0; j < (i + 1) * times; j++ ) {
            (statistics.*COUNTERS[i].increment)();
        }
    }
    return statistics;
}

void expectMultiples(const GeometryStatistics &statistics, int times) {
    for ( int i = 0; i < COUNTER_COUNT; i++ ) {
        EXPECT_EQ((statistics.*COUNTERS[i].value)(), static_cast<long>(i + 1) * times) << COUNTERS[i].name;
    }
}

}

TEST(GeometryStatisticsTest, given_counters_when_incremented_then_eachOneCountsOnItsOwn) {
    // Action
    const GeometryStatistics statistics = distinctValues(1);

    // Assert
    expectMultiples(statistics, 1);
}

TEST(GeometryStatisticsTest, given_partsOfSeveralThreads_when_totaled_then_everyCounterIsTheSumOfItsParts) {
    // 1. Arrange
    GeometryStatistics first = distinctValues(1);
    GeometryStatistics second = distinctValues(2);
    java::ArrayList<GeometryStatistics *> parts;
    parts.add(&first);
    parts.add(nullptr);
    parts.add(&second);

    // Action
    const GeometryStatistics total(&parts);

    // Assert
    expectMultiples(total, 3);
    expectMultiples(first, 1);
}

TEST(GeometryStatisticsTest, given_usedCounters_when_reset_then_allAreZero) {
    // 1. Arrange
    GeometryStatistics statistics = distinctValues(1);

    // Action
    statistics.reset();

    // Assert
    expectMultiples(statistics, 0);
    expectMultiples(GeometryStatistics(nullptr), 0);
}
