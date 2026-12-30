package vsdk.toolkit.mathCore.statistics;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class RaytraceCountersTest
{
    private boolean previousEnabled;

    @BeforeEach
    void saveEnabledFlag()
    {
        previousEnabled = RaytraceStatistics.isEnabled();
    }

    @AfterEach
    void restoreEnabledFlag()
    {
        RaytraceStatistics.setEnabled(previousEnabled);
    }

    private static long[] values(RaytraceCounters counters)
    {
        return new long[] {
            counters.getPrimaryRays(), counters.getShadowRays(), counters.getReflectionRays(),
            counters.getSceneTraversals(), counters.getObjectIntersectionTests(),
            counters.getInstanceLevelTraversals(), counters.getInstanceLevelNodeVisits(),
            counters.getInstanceLevelEntryTests(), counters.getPrimitiveLevelTraversals(),
            counters.getPrimitiveLevelNodeVisits(), counters.getPrimitiveLevelPrimitiveTests()};
    }

    /// Records a different amount of each kind of event
    private static void recordEverything(RaytraceCounters counters)
    {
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

    @Test
    void given_enabledStatistics_when_recorded_then_eachCounterHasItsEvents()
    {
        // 1. Arrange
        final RaytraceCounters counters = new RaytraceCounters();
        RaytraceStatistics.setEnabled(true);

        // Action
        recordEverything(counters);

        // Assert
        assertThat(values(counters)).containsExactly(1, 2, 3, 4, 5, 2, 110, 220, 3, 3330, 4440);
    }

    @Test
    void given_disabledStatistics_when_recorded_then_nothingIsCounted()
    {
        // 1. Arrange
        final RaytraceCounters counters = new RaytraceCounters();
        RaytraceStatistics.setEnabled(false);

        // Action
        recordEverything(counters);

        // Assert
        assertThat(values(counters)).containsOnly(0);
    }

    @Test
    void given_usedCounters_when_cleared_then_allAreZero()
    {
        // 1. Arrange
        final RaytraceCounters counters = new RaytraceCounters();
        RaytraceStatistics.setEnabled(true);
        recordEverything(counters);

        // Action
        counters.clear();

        // Assert
        assertThat(values(counters)).containsOnly(0);
    }
}
