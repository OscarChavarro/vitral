package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildSoup;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.expectSameAsBruteForce;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.randomRay;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toDoubleArray;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toIntArray;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class GridTriangleHierarchyTest
{
    @Test
    void SoupHitsMatchBruteForceExactly()
    {
        // 1. Arrange
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildSoup(3000, positions, indexes);
        GridTriangleHierarchy grid = new GridTriangleHierarchy();

        // Action / Assert
        expectSameAsBruteForce(grid, toDoubleArray(positions), toIntArray(indexes), 4000);

        // Assert
        // floor(3000^(1/3) + 1) cells along each axis
        expectEq(15, grid.getResolution());
    }

    @Test
    void SharedEdgeGridHitsMatchBruteForceExactly()
    {
        // 1. Arrange
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildGrid(40, positions, indexes);
        GridTriangleHierarchy grid = new GridTriangleHierarchy();

        // Action / Assert
        expectSameAsBruteForce(grid, toDoubleArray(positions), toIntArray(indexes), 4000);
    }

    @Test
    void CopyAnswersAsTheOriginal()
    {
        // 1. Arrange
        ArrayList<Double> positionList = new ArrayList<>();
        ArrayList<Integer> indexList = new ArrayList<>();
        buildSoup(500, positionList, indexList);
        final double[] positions = toDoubleArray(positionList);
        final int[] indexes = toIntArray(indexList);
        GridTriangleHierarchy grid = new GridTriangleHierarchy();

        // Action
        grid.build(positions, indexes);
        TriangleAccelerationStructure copied = grid.copy();

        // Assert
        assertThat(copied).isNotNull();
        expectTrue(copied.getMethod() == TriangleMeshAccelerationMethod.VOXEL_GRID);

        // Action
        final boolean matchesMesh = copied.matches(positions.length / 3, indexes.length / 3);

        // Assert
        expectTrue(matchesMesh);

        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(5);

        for ( int k = 0; k < 500; k++ ) {
            // 1. Arrange
            final Ray ray = randomRay(random, k);
            double[] t0 = {0}, u0 = {0}, v0 = {0}, t1 = {0}, u1 = {0}, v1 = {0};
            int[] tri0 = {-1}, tri1 = {-1};

            // Action
            final boolean hit0 = grid.firstHit(ray, positions, indexes, t0, u0, v0, tri0);
            final boolean hit1 = copied.firstHit(ray, positions, indexes, t1, u1, v1, tri1);

            // Assert
            assertThat(hit1).as("ray " + k).isEqualTo(hit0);
            if ( hit0 ) {
                expectEq(tri0[0], tri1[0], "ray " + k);
                expectEq(t0[0], t1[0], "ray " + k);
            }
        }
    }

    @Test
    void EmptyMeshMisses()
    {
        // 1. Arrange
        final double[] positions = new double[0];
        final int[] indexes = new int[0];
        GridTriangleHierarchy grid = new GridTriangleHierarchy();
        double[] t = {0}, u = {0}, v = {0};
        int[] triangle = {-1};

        // Action
        grid.build(positions, indexes);
        final boolean hitFound = grid.firstHit(new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1)),
            positions, indexes, t, u, v, triangle);

        // Assert
        expectFalse(hitFound);
        expectEq(0, grid.getNodeCount());
    }

    @Test
    void given_aBuiltGrid_when_measured_then_itIsOneLevelWithTheDataOfItsTriangles()
    {
        // 1. Arrange
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        GridTriangleHierarchy empty = new GridTriangleHierarchy();
        GridTriangleHierarchy hierarchy = new GridTriangleHierarchy();
        buildSoup(200, positions, indexes);

        // Action
        hierarchy.build(toDoubleArray(positions), toIntArray(indexes));

        // Assert
        assertThat(empty.getDepth()).isZero();
        assertThat(empty.getResolution()).isZero();
        assertThat(hierarchy.getDepth()).isEqualTo(1);
        assertThat(hierarchy.getResolution()).isGreaterThan(1);
        // At least the box (6 doubles) of each triangle
        assertThat(hierarchy.getSizeInBytes()).isGreaterThan(empty.getSizeInBytes() + 200*6*8);
    }
}
