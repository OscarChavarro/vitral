package vsdk.toolkit.mathCore.statistics;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTriangleHierarchy;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationStructure;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toDoubleArray;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toIntArray;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/mathCore/statistics/RaytraceStatisticsTest.cpp`;
each test method has the name of its cpp test, and the `given_` ones only exist
in Java.
*/
class RaytraceStatisticsTest
{
    @Test
    void CountsHierarchyWork()
    {
        // 1. Arrange
        ArrayList<Double> positionList = new ArrayList<>();
        ArrayList<Integer> indexList = new ArrayList<>();
        buildGrid(20, positionList, indexList);
        final double[] positions = toDoubleArray(positionList);
        final int[] indexes = toIntArray(indexList);
        BinnedSahTriangleHierarchy hierarchy = new BinnedSahTriangleHierarchy();
        hierarchy.build(positions, indexes);
        final Ray ray = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        double[] t = {0}, u = {0}, v = {0};
        int[] triangle = {-1};

        // Action
        RaytraceStatistics.setEnabled(false);
        RaytraceStatistics.reset();
        final boolean firstHitFound = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

        // Assert
        assertThat(firstHitFound).isTrue();
        expectEq(0, RaytraceStatistics.getPrimitiveLevelTraversals());

        // Action
        RaytraceStatistics.setEnabled(true);
        final boolean secondHitFound = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

        // Assert
        final long visits = RaytraceStatistics.getPrimitiveLevelNodeVisits();
        final long tests = RaytraceStatistics.getPrimitiveLevelPrimitiveTests();
        assertThat(secondHitFound).isTrue();
        expectEq(1, RaytraceStatistics.getPrimitiveLevelTraversals());
        expectGt(visits, 0);
        expectGt(tests, 0);
        expectLt(tests, (long)(indexes.length / 3));
        expectLe(visits, hierarchy.getNodeCount());

        // Action
        TriangleAccelerationStructure.firstHitBruteForce(ray, positions, indexes, t, u, v, triangle);

        // Assert
        expectEq(2, RaytraceStatistics.getPrimitiveLevelTraversals());
        expectEq(tests + (long)(indexes.length / 3),
            RaytraceStatistics.getPrimitiveLevelPrimitiveTests());
        expectEq(visits, RaytraceStatistics.getPrimitiveLevelNodeVisits());
        RaytraceStatistics.setEnabled(false);
        RaytraceStatistics.reset();
    }

    private boolean previousEnabled;

    @BeforeEach
    void startFromZero()
    {
        previousEnabled = RaytraceStatistics.isEnabled();
        RaytraceStatistics.reset();
    }

    @AfterEach
    void restoreGlobalState()
    {
        RaytraceStatistics.setEnabled(previousEnabled);
        RaytraceStatistics.reset();
    }

    /// The text of printSummary, with one trimmed line per element
    private static String[] summary()
    {
        final ByteArrayOutputStream captured = new ByteArrayOutputStream();
        final PrintStream previous = System.out;
        System.setOut(new PrintStream(captured, true, StandardCharsets.UTF_8));
        try {
            RaytraceStatistics.printSummary();
        }
        finally {
            System.setOut(previous);
        }
        return captured.toString(StandardCharsets.UTF_8).lines()
            .map(String::trim).toArray(String[]::new);
    }

    /// Records a different amount of each kind of event
    private static void recordEverything()
    {
        for ( int i = 0; i < 9; i++ ) {
            if ( i < 1 ) RaytraceStatistics.recordPrimaryRay();
            if ( i < 2 ) RaytraceStatistics.recordShadowRay();
            if ( i < 3 ) RaytraceStatistics.recordReflectionRay();
            if ( i < 4 ) RaytraceStatistics.recordSceneTraversal();
            if ( i < 6 ) RaytraceStatistics.recordObjectIntersectionTest();
            if ( i < 5 ) RaytraceStatistics.recordRayWithT();
            if ( i < 7 ) RaytraceStatistics.recordRayHitInstance();
            if ( i < 8 ) RaytraceStatistics.recordHitInfoClone();
            RaytraceStatistics.recordGeometryDetailComputation();
        }
        RaytraceStatistics.recordInstanceLevelTraversal(10, 20);
        RaytraceStatistics.recordInstanceLevelTraversal(null, 0, 0);
        RaytraceStatistics.recordPrimitiveLevelTraversal(30, 40);
        RaytraceStatistics.recordPrimitiveLevelTraversal(null, 0, 0);
        RaytraceStatistics.recordPrimitiveLevelTraversal(null, 300, 400);
    }

    @Test
    void given_enabledStatistics_when_recorded_then_summaryHasEveryCounter()
    {
        // 1. Arrange
        RaytraceStatistics.setEnabled(true);

        // Action
        recordEverything();
        final String[] summary = summary();

        // Assert
        assertThat(summary).containsExactly(
            "Ray statistics:",
            "Primary rays: 1",
            "Shadow rays: 2",
            "Reflection rays: 3",
            "Total rays cast: 6",
            "Scene traversals: 4",
            "Object intersection tests: 6",
            "Ray.withT calls: 5",
            "RayHit instances: 7",
            "Hit info clones: 8",
            "Geometry detail computations: 9",
            "Avg. object tests / traversal: 1.5",
            "Instance level: 2 traversals, 10 node visits, 20 entry tests",
            "Primitive level: 3 traversals, 330 node visits, 440 primitive tests");
        assertThat(RaytraceStatistics.getPrimaryRays()).isEqualTo(1L);
        assertThat(RaytraceStatistics.getShadowRays()).isEqualTo(2L);
        assertThat(RaytraceStatistics.getInstanceLevelTraversals()).isEqualTo(2L);
        assertThat(RaytraceStatistics.getInstanceLevelNodeVisits()).isEqualTo(10L);
        assertThat(RaytraceStatistics.getInstanceLevelEntryTests()).isEqualTo(20L);
    }

    @Test
    void given_noTraversals_when_printSummary_then_averageIsOmitted()
    {
        // 1. Arrange
        RaytraceStatistics.setEnabled(true);

        // Action
        final String[] summary = summary();

        // Assert
        assertThat(summary).contains("Scene traversals: 0").noneMatch(line -> line.startsWith("Avg."));
    }

    @Test
    void given_disabledStatistics_when_recorded_then_nothingIsCountedNorPrinted()
    {
        // 1. Arrange
        RaytraceStatistics.setEnabled(false);

        // Action
        recordEverything();
        final String[] disabledSummary = summary();
        RaytraceStatistics.setEnabled(true);
        final String[] enabledSummary = summary();

        // Assert
        assertThat(disabledSummary).isEmpty();
        assertThat(enabledSummary).contains("Total rays cast: 0", "Geometry detail computations: 0",
            "Instance level: 0 traversals, 0 node visits, 0 entry tests",
            "Primitive level: 0 traversals, 0 node visits, 0 primitive tests");
    }

    @Test
    void given_countersOfAThread_when_merged_then_totalsGrowAndCountersAreCleared()
    {
        // 1. Arrange
        final RaytraceCounters counters = new RaytraceCounters();
        RaytraceStatistics.setEnabled(true);
        RaytraceStatistics.recordPrimaryRay();
        for ( int i = 0; i < 5; i++ ) {
            if ( i < 1 ) counters.recordPrimaryRay();
            if ( i < 2 ) counters.recordReflectionRay();
            if ( i < 3 ) counters.recordShadowRay();
            if ( i < 4 ) counters.recordSceneTraversal();
            counters.recordObjectIntersectionTest();
        }
        RaytraceStatistics.recordInstanceLevelTraversal(counters, 10, 20);
        RaytraceStatistics.recordPrimitiveLevelTraversal(counters, 30, 40);
        final long traversalsBeforeMerge = RaytraceStatistics.getPrimitiveLevelTraversals();

        // Action
        RaytraceStatistics.merge(counters);

        // Assert
        assertThat(traversalsBeforeMerge).isZero();
        assertThat(counters.getPrimaryRays()).isZero();
        assertThat(summary()).contains("Primary rays: 2", "Reflection rays: 2",
            "Shadow rays: 3", "Scene traversals: 4", "Object intersection tests: 5",
            "Instance level: 1 traversals, 10 node visits, 20 entry tests",
            "Primitive level: 1 traversals, 30 node visits, 40 primitive tests");
    }

    @Test
    void given_disabledStatistics_when_merged_then_countersAreClearedWithoutTotals()
    {
        // 1. Arrange
        final RaytraceCounters counters = new RaytraceCounters();
        RaytraceStatistics.setEnabled(true);
        counters.recordPrimaryRay();
        RaytraceStatistics.setEnabled(false);

        // Action
        RaytraceStatistics.merge(counters);

        // Assert
        assertThat(counters.getPrimaryRays()).isZero();
        assertThat(RaytraceStatistics.getPrimaryRays()).isZero();
    }
}
