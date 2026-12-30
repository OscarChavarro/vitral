#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"

// Turbo C++ counterpart of cpp

TEST(RenderRayStatisticsTest, StartsCleared) {
    // Action
    const RenderRayStatistics statistics;

    // Assert
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getShadowRays(), 0);
    EXPECT_EQ(statistics.getShadowCacheHits(), 0);
    EXPECT_EQ(statistics.getReflectedRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
    EXPECT_EQ(statistics.getTransmittedRays(), 0);
}

TEST(RenderRayStatisticsTest, RecordsEachPurpose) {
    // 1. Arrange
    RenderRayStatistics statistics;

    // Action
    statistics.recordRay();
    statistics.recordRay();
    statistics.recordShadowRay();
    statistics.recordShadowCacheHit();
    statistics.recordReflectedRay();
    statistics.recordRefractedRay();
    statistics.recordRefractedRay();
    statistics.recordTransmittedRay();

    // Assert
    EXPECT_EQ(statistics.getRays(), 2);
    EXPECT_EQ(statistics.getShadowRays(), 1);
    EXPECT_EQ(statistics.getShadowCacheHits(), 1);
    EXPECT_EQ(statistics.getReflectedRays(), 1);
    EXPECT_EQ(statistics.getRefractedRays(), 2);
    EXPECT_EQ(statistics.getTransmittedRays(), 1);

    // Action
    statistics.clear();

    // Assert
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
}

TEST(RenderRayStatisticsTest, AddsPerThreadParts) {
    // 1. Arrange
    int i;
    int j;
    RenderRayStatistics total;
    RenderRayStatistics parts[3];
    for ( i = 0; i < 3; i++ ) {
        for ( j = 0; j <= i; j++ ) {
            parts[i].recordShadowRay();
            parts[i].recordRay();
        }
        parts[i].recordShadowCacheHit();
    }

    // Action
    for ( i = 0; i < 3; i++ ) {
        total.add(parts[i]);
    }

    // Assert
    EXPECT_EQ(total.getShadowRays(), 6);
    EXPECT_EQ(total.getRays(), 6);
    EXPECT_EQ(total.getShadowCacheHits(), 3);
    EXPECT_EQ(parts[2].getShadowRays(), 3);
}

VITRAL_TEST_MAIN()
