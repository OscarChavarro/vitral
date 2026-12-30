package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.addTriangle;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.addVertex;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildSoup;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.expectSameAsBruteForce;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toDoubleArray;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toIntArray;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class BinnedSahTriangleHierarchyTest
{
    @Test
    void SoupHitsMatchBruteForceExactly()
    {
        // 1. Arrange
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildSoup(3000, positions, indexes);

        // Action / Assert
        expectSameAsBruteForce(toDoubleArray(positions), toIntArray(indexes), 4000);
    }

    @Test
    void SharedEdgeGridHitsMatchBruteForceExactly()
    {
        // 1. Arrange
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildGrid(40, positions, indexes);

        // Action / Assert
        expectSameAsBruteForce(toDoubleArray(positions), toIntArray(indexes), 4000);
    }

    @Test
    void BuildIsDeterministicAndBounded()
    {
        // 1. Arrange
        ArrayList<Double> positionList = new ArrayList<>();
        ArrayList<Integer> indexList = new ArrayList<>();
        buildSoup(2000, positionList, indexList);
        final double[] positions = toDoubleArray(positionList);
        final int[] indexes = toIntArray(indexList);
        BinnedSahTriangleHierarchy a = new BinnedSahTriangleHierarchy();
        BinnedSahTriangleHierarchy b = new BinnedSahTriangleHierarchy();
        // Every triangle appears exactly once in the leaves.
        ArrayList<Integer> seen = new ArrayList<>();

        // Action
        a.build(positions, indexes);
        b.build(positions, indexes);

        // Assert
        final int[] orderA = a.getHierarchy().getPrimitiveOrder();
        final int[] orderB = b.getHierarchy().getPrimitiveOrder();
        assertThat(b.getNodeCount()).isEqualTo(a.getNodeCount());
        for ( int i = 0; i < orderA.length; i++ ) {
            expectEq(orderA[i], orderB[i]);
        }
        expectLe(a.getDepth(), BinnedSahHierarchy.MAXIMUM_DEPTH);
        expectLe(a.getNodeCount(), 2L * 2000 - 1);
        expectGt(a.getDepth(), 5);

        // Action
        for ( int i = 0; i < 2000; i++ ) seen.add(0);
        final BinnedSahHierarchy hierarchyA = a.getHierarchy();
        for ( int i = 0; i < hierarchyA.getNodeCount(); i++ ) {
            for ( int k = 0; k < hierarchyA.getCount(i); k++ ) {
                final int p = orderA[hierarchyA.getLeftOrFirst(i) + k];
                seen.set(p, seen.get(p) + 1);
            }
        }

        // Assert
        for ( int i = 0; i < 2000; i++ ) expectEq(1, seen.get(i), "" + i);
    }

    @Test
    void CoincidentCentroidsStillSplit()
    {
        // 1. Arrange
        ArrayList<Double> positionList = new ArrayList<>();
        ArrayList<Integer> indexList = new ArrayList<>();
        for ( int i = 0; i < 100; i++ ) {
            addVertex(positionList, -1, -1, 0);
            addVertex(positionList, 1, -1, 0);
            addVertex(positionList, 0, 2, 0);
            addTriangle(indexList, 3 * i, 3 * i + 1, 3 * i + 2);
        }
        final double[] positions = toDoubleArray(positionList);
        final int[] indexes = toIntArray(indexList);
        BinnedSahTriangleHierarchy hierarchy = new BinnedSahTriangleHierarchy();
        double[] t = {0}, u = {0}, v = {0};
        int[] triangle = {-1};

        // Action
        hierarchy.build(positions, indexes);
        final boolean hitFound =
            hierarchy.firstHit(new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1)),
            positions, indexes, t, u, v, triangle);

        // Assert
        expectGt(hierarchy.getNodeCount(), 1);
        assertThat(hitFound).isTrue();
        expectEq(0, triangle[0]);  // ties go to the lowest index, as brute force
        expectDoubleEq(1.0, t[0]);
    }

    @Test
    void EmptyMeshMisses()
    {
        // 1. Arrange
        final double[] positions = new double[0];
        final int[] indexes = new int[0];
        BinnedSahTriangleHierarchy hierarchy = new BinnedSahTriangleHierarchy();
        double[] t = {0}, u = {0}, v = {0};
        int[] triangle = {-1};

        // Action
        hierarchy.build(positions, indexes);
        final boolean hitFound =
            hierarchy.firstHit(new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1)),
            positions, indexes, t, u, v, triangle);

        // Assert
        expectFalse(hitFound);
    }
}
