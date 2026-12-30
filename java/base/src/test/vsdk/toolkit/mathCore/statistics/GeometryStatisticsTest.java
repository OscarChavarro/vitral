package vsdk.toolkit.mathCore.statistics;

import java.util.Arrays;
import java.util.List;
import java.util.function.Consumer;
import java.util.function.ToLongFunction;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class GeometryStatisticsTest
{
    private record Counter(String name, Consumer<GeometryStatistics> increment,
        ToLongFunction<GeometryStatistics> value)
    {
    }

    private static final List<Counter> COUNTERS = List.of(
        new Counter("raySphereTests",
            GeometryStatistics::incrementRaySphereTests, GeometryStatistics::getRaySphereTests),
        new Counter("raySphereTestsSucceeded",
            GeometryStatistics::incrementRaySphereTestsSucceeded, GeometryStatistics::getRaySphereTestsSucceeded),
        new Counter("rayBoxTests",
            GeometryStatistics::incrementRayBoxTests, GeometryStatistics::getRayBoxTests),
        new Counter("rayBoxTestsSucceeded",
            GeometryStatistics::incrementRayBoxTestsSucceeded, GeometryStatistics::getRayBoxTestsSucceeded),
        new Counter("rayBlobTests",
            GeometryStatistics::incrementRayBlobTests, GeometryStatistics::getRayBlobTests),
        new Counter("rayBlobTestsSucceeded",
            GeometryStatistics::incrementRayBlobTestsSucceeded, GeometryStatistics::getRayBlobTestsSucceeded),
        new Counter("rayPlaneTests",
            GeometryStatistics::incrementRayPlaneTests, GeometryStatistics::getRayPlaneTests),
        new Counter("rayPlaneTestsSucceeded",
            GeometryStatistics::incrementRayPlaneTestsSucceeded, GeometryStatistics::getRayPlaneTestsSucceeded),
        new Counter("rayTriangleTests",
            GeometryStatistics::incrementRayTriangleTests, GeometryStatistics::getRayTriangleTests),
        new Counter("rayTriangleTestsSucceeded",
            GeometryStatistics::incrementRayTriangleTestsSucceeded, GeometryStatistics::getRayTriangleTestsSucceeded),
        new Counter("rayQuadricTests",
            GeometryStatistics::incrementRayQuadricTests, GeometryStatistics::getRayQuadricTests),
        new Counter("rayQuadricTestsSucceeded",
            GeometryStatistics::incrementRayQuadricTestsSucceeded, GeometryStatistics::getRayQuadricTestsSucceeded),
        new Counter("rayPolyTests",
            GeometryStatistics::incrementRayPolyTests, GeometryStatistics::getRayPolyTests),
        new Counter("rayPolyTestsSucceeded",
            GeometryStatistics::incrementRayPolyTestsSucceeded, GeometryStatistics::getRayPolyTestsSucceeded),
        new Counter("rayBicubicTests",
            GeometryStatistics::incrementRayBicubicTests, GeometryStatistics::getRayBicubicTests),
        new Counter("rayBicubicTestsSucceeded",
            GeometryStatistics::incrementRayBicubicTestsSucceeded, GeometryStatistics::getRayBicubicTestsSucceeded),
        new Counter("rayHtFieldTests",
            GeometryStatistics::incrementRayHtFieldTests, GeometryStatistics::getRayHtFieldTests),
        new Counter("rayHtFieldTestsSucceeded",
            GeometryStatistics::incrementRayHtFieldTestsSucceeded, GeometryStatistics::getRayHtFieldTestsSucceeded),
        new Counter("boundingRegionTests",
            GeometryStatistics::incrementBoundingRegionTests, GeometryStatistics::getBoundingRegionTests),
        new Counter("boundingRegionTestsSucceeded",
            GeometryStatistics::incrementBoundingRegionTestsSucceeded, GeometryStatistics::getBoundingRegionTestsSucceeded),
        new Counter("clippingRegionTests",
            GeometryStatistics::incrementClippingRegionTests, GeometryStatistics::getClippingRegionTests),
        new Counter("clippingRegionTestsSucceeded",
            GeometryStatistics::incrementClippingRegionTestsSucceeded, GeometryStatistics::getClippingRegionTestsSucceeded));

    /**
    Increments the counter i (i + 1) * times times, so each one has a
    different value.
    */
    private static GeometryStatistics distinctValues(int times)
    {
        final GeometryStatistics statistics = new GeometryStatistics();
        for ( int i = 0; i < COUNTERS.size(); i++ ) {
            for ( int j = 0; j < (i + 1) * times; j++ ) {
                COUNTERS.get(i).increment().accept(statistics);
            }
        }
        return statistics;
    }

    private static void expectMultiples(GeometryStatistics statistics, int times)
    {
        for ( int i = 0; i < COUNTERS.size(); i++ ) {
            assertThat(COUNTERS.get(i).value().applyAsLong(statistics))
                .as(COUNTERS.get(i).name()).isEqualTo((long)(i + 1) * times);
        }
    }

    @Test
    void given_counters_when_incremented_then_eachOneCountsOnItsOwn()
    {
        // Action
        final GeometryStatistics statistics = distinctValues(1);

        // Assert
        expectMultiples(statistics, 1);
    }

    @Test
    void given_partsOfSeveralThreads_when_totaled_then_everyCounterIsTheSumOfItsParts()
    {
        // 1. Arrange
        final GeometryStatistics first = distinctValues(1);
        final GeometryStatistics second = distinctValues(2);

        // Action
        final GeometryStatistics total =
            new GeometryStatistics(Arrays.asList(first, null, second));

        // Assert
        expectMultiples(total, 3);
        expectMultiples(first, 1);
    }

    @Test
    void given_usedCounters_when_reset_then_allAreZero()
    {
        // 1. Arrange
        final GeometryStatistics statistics = distinctValues(1);

        // Action
        statistics.reset();

        // Assert
        expectMultiples(statistics, 0);
        expectMultiples(new GeometryStatistics(null), 0);
    }
}
