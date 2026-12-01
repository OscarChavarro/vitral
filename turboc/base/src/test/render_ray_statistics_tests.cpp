#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"

// Turbo C++ counterpart of the cpp `render_ray_statistics_tests.cpp`

TEST(RenderRayStatisticsTest, StartsCleared) {
    const RenderRayStatistics statistics;
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getShadowRays(), 0);
    EXPECT_EQ(statistics.getShadowCacheHits(), 0);
    EXPECT_EQ(statistics.getReflectedRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
    EXPECT_EQ(statistics.getTransmittedRays(), 0);
}

TEST(RenderRayStatisticsTest, RecordsEachPurpose) {
    RenderRayStatistics statistics;
    statistics.recordRay();
    statistics.recordRay();
    statistics.recordShadowRay();
    statistics.recordShadowCacheHit();
    statistics.recordReflectedRay();
    statistics.recordRefractedRay();
    statistics.recordRefractedRay();
    statistics.recordTransmittedRay();
    EXPECT_EQ(statistics.getRays(), 2);
    EXPECT_EQ(statistics.getShadowRays(), 1);
    EXPECT_EQ(statistics.getShadowCacheHits(), 1);
    EXPECT_EQ(statistics.getReflectedRays(), 1);
    EXPECT_EQ(statistics.getRefractedRays(), 2);
    EXPECT_EQ(statistics.getTransmittedRays(), 1);

    statistics.clear();
    EXPECT_EQ(statistics.getRays(), 0);
    EXPECT_EQ(statistics.getRefractedRays(), 0);
}

TEST(RenderRayStatisticsTest, AddsPerThreadParts) { int i; int j;
    RenderRayStatistics total;
    RenderRayStatistics parts[3];
    for ( i = 0; i < 3; i++ ) {
        for ( j = 0; j <= i; j++ ) {
            parts[i].recordShadowRay();
            parts[i].recordRay();
        }
        parts[i].recordShadowCacheHit();
    }
    for ( i = 0; i < 3; i++ ) {
        total.add(parts[i]);
    }
    EXPECT_EQ(total.getShadowRays(), 6);
    EXPECT_EQ(total.getRays(), 6);
    EXPECT_EQ(total.getShadowCacheHits(), 3);
    EXPECT_EQ(parts[2].getShadowRays(), 3);
}

VITRAL_TEST_MAIN()
