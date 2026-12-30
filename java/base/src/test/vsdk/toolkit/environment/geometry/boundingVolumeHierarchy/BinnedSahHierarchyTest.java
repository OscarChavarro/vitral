package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;
import java.util.List;
import java.util.stream.IntStream;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;
import vsdk.toolkit.environment.geometry.element.Ray;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static org.assertj.core.api.Assertions.assertThat;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class BinnedSahHierarchyTest
{
    // Leaf size parameter: leaves never exceed twice the requested size (they
    // may keep up to that when a split is not cheaper), and size 1 gives one
    // primitive per leaf on boxes that never share a centroid.
    @Test
    void MaximumLeafSizeIsHonored()
    {
        // 1. Arrange
        ArrayList<Double> boxes = new ArrayList<>();
        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(5);
        for ( int i = 0; i < 500; i++ ) {
            final double x = random.next() * 10, y = random.next() * 10, z = random.next() * 10;
            boxes.add(x); boxes.add(y); boxes.add(z);
            boxes.add(x + 0.1); boxes.add(y + 0.1); boxes.add(z + 0.1);
        }

        for ( int leafSize = 1; leafSize <= 8; leafSize *= 2 ) {
            BinnedSahHierarchy hierarchy = new BinnedSahHierarchy();
            int largest = 0;

            // Action
            hierarchy.build(boxes, leafSize);

            // Assert
            for ( int i = 0; i < hierarchy.getNodeCount(); i++ ) {
                if ( hierarchy.getCount(i) > largest ) largest = hierarchy.getCount(i);
            }
            expectLe(largest, 2 * leafSize, "" + leafSize);
            if ( leafSize == 1 ) {
                expectEq(1, largest);
                expectEq(2L * 500 - 1, hierarchy.getNodeCount());
            }
        }

        // Action
        BinnedSahHierarchy byDefault = new BinnedSahHierarchy();
        BinnedSahHierarchy explicitDefault = new BinnedSahHierarchy();
        byDefault.build(boxes);
        explicitDefault.build(boxes, BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE);

        // Assert
        expectEq(byDefault.getNodeCount(), explicitDefault.getNodeCount());
    }

    /** Spheres of radius 0.5 with their centers on the x axis, at 0, 1, ..., n - 1. */
    private static ArrayList<Double> rowOfBoxes(int n)
    {
        ArrayList<Double> boxes = new ArrayList<>();
        for ( int i = 0; i < n; i++ ) {
            boxes.addAll(List.of(i - 0.5, -0.5, -0.5, i + 0.5, 0.5, 0.5));
        }
        return boxes;
    }

    /** Counts the visits of each primitive, and stops at a given one. */
    private static BinnedSahStoppingLeafVisitor counting(int[] visits, int last)
    {
        return (primitive, inOutBestT) -> {
            visits[primitive]++;
            return primitive == last;
        };
    }

    /** The ray comes from (-10, 0, 0). */
    private static BinnedSahLeafVisitor nearest(int[] nearest)
    {
        return (primitive, inOutBestT) -> {
            final double t = primitive + 9.5;
            if ( t < inOutBestT[0] ) {
                inOutBestT[0] = t;
                nearest[0] = primitive;
            }
        };
    }

    @Test
    void given_aVisitorWhichMayStop_when_traversed_then_eachCrossedBoxIsVisitedOnceUntilItStops()
    {
        // 1. Arrange
        final int n = 40;
        final BinnedSahHierarchy hierarchy = new BinnedSahHierarchy();
        final Ray alongTheRow = new Ray(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0));
        final Ray above = new Ray(new Vector3Dd(-10, 0, 3), new Vector3Dd(1, 0, 0));
        final int[] all = new int[n];
        final int[] stopped = new int[n];
        final int[] missed = new int[n];
        final long[] nodeVisits = {0};
        final long[] entryTests = {0};
        final long[] stoppedVisits = {0};
        final long[] missedTests = {0};
        hierarchy.build(rowOfBoxes(n), 1);

        // Action
        final boolean completed = hierarchy.traverse(alongTheRow, counting(all, -1), new double[] {1e30},
            nodeVisits, entryTests);
        hierarchy.traverse(alongTheRow, counting(stopped, 0), new double[] {1e30}, stoppedVisits, new long[1]);
        hierarchy.traverse(above, counting(missed, -1), new double[] {1e30}, new long[1], missedTests);

        // Assert
        assertThat(completed).isTrue();
        assertThat(all).containsOnly(1);
        assertThat(entryTests[0]).isEqualTo(n);
        // The leaves are visited from the nearest one
        assertThat(stopped[0]).isEqualTo(1);
        assertThat(IntStream.of(stopped).sum()).isLessThan(n);
        assertThat(stoppedVisits[0]).isLessThan(nodeVisits[0]);
        assertThat(missed).containsOnly(0);
        assertThat(missedTests[0]).isZero();
    }

    @Test
    void given_aRow_when_askingTheClosest_then_theOthersAreSkipped()
    {
        // 1. Arrange
        final BinnedSahHierarchy hierarchy = new BinnedSahHierarchy();
        final int[] nearest = {-1};
        final double[] bestT = {1e30};
        hierarchy.build(rowOfBoxes(40));

        // Action
        final boolean completed = hierarchy.traverseClosest(
            new Ray(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0)), nearest(nearest), bestT);

        // Assert
        assertThat(completed).isTrue();
        assertThat(nearest[0]).isZero();
        assertThat(bestT[0]).isEqualTo(9.5);
    }

    @Test
    void given_noPrimitives_when_traversed_then_nothingIsVisited()
    {
        // 1. Arrange
        final BinnedSahHierarchy hierarchy = new BinnedSahHierarchy();
        final int[] visits = {0};
        final int[] nearest = {-1};
        final Ray ray = new Ray(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0));
        final double[] bestT = {7};
        final long[] nodeVisits = {0};
        hierarchy.build(new ArrayList<Double>());

        // Action
        final boolean completed = hierarchy.traverse(ray, counting(visits, -1), bestT, nodeVisits, new long[1]);
        final boolean closestCompleted = hierarchy.traverseClosest(ray, nearest(nearest), bestT);

        // Assert
        assertThat(completed).isTrue();
        assertThat(closestCompleted).isTrue();
        assertThat(visits[0]).isZero();
        assertThat(nearest[0]).isEqualTo(-1);
        assertThat(bestT[0]).isEqualTo(7);
        assertThat(nodeVisits[0]).isZero();
        // Only the root, a leaf without primitives
        assertThat(hierarchy.getNodeCount()).isEqualTo(1);
        assertThat(hierarchy.getDepth()).isEqualTo(1);
    }

    @Test
    void given_morePrimitives_when_measured_then_theSizeGrowsWithTheNodes()
    {
        // 1. Arrange
        // Without boxes at the same place each primitive has its leaf: 2n - 1 nodes
        final BinnedSahHierarchy small = new BinnedSahHierarchy();
        final BinnedSahHierarchy large = new BinnedSahHierarchy();

        // Action
        final int emptySize = small.getSizeInBytes();
        small.build(rowOfBoxes(10), 0);
        large.build(rowOfBoxes(20), 0);

        // Assert
        assertThat(small.getNodeCount()).isEqualTo(19);
        assertThat(large.getNodeCount()).isEqualTo(39);
        // Per node: its box (6 doubles) and two links; and an integer per primitive
        assertThat(small.getSizeInBytes()).isEqualTo(emptySize + 19*(6*8 + 2*4) + 10*4);
        assertThat(large.getSizeInBytes()).isEqualTo(emptySize + 39*(6*8 + 2*4) + 20*4);
    }
}
