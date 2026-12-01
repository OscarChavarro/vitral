package vsdk.toolkit.common.statistics;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of `cpp/base/src/test/render_ray_statistics_tests.cpp`; each test
method is named `<cpp suite>_<cpp test>`.
*/
class RenderRayStatisticsTest
{
    @Test
    void RenderRayStatisticsTest_StartsCleared()
    {
        final RenderRayStatistics statistics = new RenderRayStatistics();
        expectEq(statistics.getRays(), 0);
        expectEq(statistics.getShadowRays(), 0);
        expectEq(statistics.getShadowCacheHits(), 0);
        expectEq(statistics.getReflectedRays(), 0);
        expectEq(statistics.getRefractedRays(), 0);
        expectEq(statistics.getTransmittedRays(), 0);
    }

    @Test
    void RenderRayStatisticsTest_RecordsEachPurpose()
    {
        RenderRayStatistics statistics = new RenderRayStatistics();
        statistics.recordRay();
        statistics.recordRay();
        statistics.recordShadowRay();
        statistics.recordShadowCacheHit();
        statistics.recordReflectedRay();
        statistics.recordRefractedRay();
        statistics.recordRefractedRay();
        statistics.recordTransmittedRay();
        expectEq(statistics.getRays(), 2);
        expectEq(statistics.getShadowRays(), 1);
        expectEq(statistics.getShadowCacheHits(), 1);
        expectEq(statistics.getReflectedRays(), 1);
        expectEq(statistics.getRefractedRays(), 2);
        expectEq(statistics.getTransmittedRays(), 1);

        statistics.clear();
        expectEq(statistics.getRays(), 0);
        expectEq(statistics.getRefractedRays(), 0);
    }

    @Test
    void RenderRayStatisticsTest_AddsPerThreadParts()
    {
        RenderRayStatistics total = new RenderRayStatistics();
        RenderRayStatistics[] parts = new RenderRayStatistics[3];
        for ( int i = 0; i < 3; i++ ) {
            parts[i] = new RenderRayStatistics();
        }
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j <= i; j++ ) {
                parts[i].recordShadowRay();
                parts[i].recordRay();
            }
            parts[i].recordShadowCacheHit();
        }
        for ( int i = 0; i < 3; i++ ) {
            total.add(parts[i]);
        }
        expectEq(total.getShadowRays(), 6);
        expectEq(total.getRays(), 6);
        expectEq(total.getShadowCacheHits(), 3);
        expectEq(parts[2].getShadowRays(), 3);
    }
}
