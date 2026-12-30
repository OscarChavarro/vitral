package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.assignMeshArrays;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildSoup;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.randomRay;
import static org.assertj.core.api.Assertions.within;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroupTest.cpp`;
each test method has the name of its cpp test.
*/
class TriangleMeshGroupTest
{
    @Test
    void MeshHierarchyHitsMatchLinearLoop()
        throws CloneNotSupportedException
    {
        // 1. Arrange
        TriangleMeshGroup linear = new TriangleMeshGroup();
        TriangleMeshGroup accelerated = new TriangleMeshGroup();
        for ( int m = 0; m < 60; m++ ) {
            ArrayList<Double> positions = new ArrayList<>();
            ArrayList<Integer> indexes = new ArrayList<>();
            if ( m % 3 == 0 ) {
                buildGrid(4, positions, indexes);
                for ( int i = 0; i < positions.size(); i += 3 ) {
                    positions.set(i, positions.get(i) * 0.2 + (m % 6) * 0.3 - 0.9);
                    positions.set(i + 1, positions.get(i + 1) * 0.2 + (m / 6) * 0.2 - 0.9);
                }
            }
            else {
                buildSoup(40, positions, indexes);
            }
            TriangleMesh mesh = new TriangleMesh();
            assignMeshArrays(mesh, positions, indexes);
            // cpp `addMesh` stores a copy; Java stores the reference, so each
            // group gets its own mesh object.
            linear.addMesh(mesh);
            accelerated.addMesh(mesh.clone());
        }
        double[] preparedBounds = new double[6];

        // Action
        accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        assertThat(accelerated.getMeshHierarchy()).isNotNull();
        assertThat(linear.getMeshHierarchy()).isNull();

        // Action
        final boolean preparedMinMaxAvailable = accelerated.getPreparedMinMax(preparedBounds);

        // Assert
        double[] walked = accelerated.getMinMax();
        assertThat(preparedMinMaxAvailable).isTrue();
        for ( int i = 0; i < 6; i++ ) expectEq(walked[i], preparedBounds[i], "" + i);

        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(5);
        int hits = 0;

        for ( int k = 0; k < 3000; k++ ) {
            // 1. Arrange
            final Ray ray = randomRay(random, k);
            RayHit hit0 = new RayHit();
            RayHit hit1 = new RayHit();

            // Action
            final boolean found0 = linear.doIntersectionFirstHit(ray, hit0);
            final boolean found1 = accelerated.doIntersectionFirstHit(ray, hit1);

            // Assert
            assertThat(found1).as("ray " + k).isEqualTo(found0);
            // The identity of the hit travels in the hit, not in the group
            expectEq(hit0.getMeshIndex(), hit1.getMeshIndex(), "ray " + k);
            expectEq(hit0.getTriangleIndex(), hit1.getTriangleIndex(), "ray " + k);
            expectEq(found0, hit0.getMeshIndex() >= 0, "ray " + k);
            expectEq(found0, hit0.getTriangleIndex() >= 0, "ray " + k);
            if ( found0 ) {
                hits++;
                expectEq(hit0.getPoint(), hit1.getPoint(), "ray " + k);
                expectEq(hit0.getNormal(), hit1.getNormal(), "ray " + k);
            }
        }

        // Action
        accelerated.addMesh(new TriangleMesh());  // drops the top level

        // Assert
        expectGt(hits, 300);
        assertThat(accelerated.getMeshHierarchy()).isNull();

        // Action
        accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod.BRUTE_FORCE);

        // Assert
        assertThat(accelerated.getMeshHierarchy()).isNull();
    }

    @Test
    void given_negativeCoordinates_when_askingTheBox_then_itContainsOnlyTheMeshes()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup();
        for ( int i = 0; i < 2; i++ ) {
            TriangleMesh mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(2);
            for ( int k = 0; k < 6; k++ ) {
                mesh.getVertexPositions()[k] = -10*i - 1 - k;
            }
            group.addMesh(mesh);
        }

        // Action
        double[] minMax = group.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(-14, -15, -16, -1, -2, -3);
    }

    /** Two unit triangles on the planes z = 0 and z = 1. */
    private static ArrayList<TriangleMesh> twoTriangles()
    {
        ArrayList<TriangleMesh> meshes = new ArrayList<>();
        for ( int i = 0; i < 2; i++ ) {
            double[] positions = {0, 0, i, 1, 0, i, 0, 1, i};
            TriangleMesh mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(3);
            mesh.initTriangleArrays(1);
            System.arraycopy(positions, 0, mesh.getVertexPositions(), 0, 9);
            for ( int k = 0; k < 3; k++ ) {
                mesh.getTriangleIndexes()[k] = k;
            }
            mesh.calculateNormals();
            meshes.add(mesh);
        }
        return meshes;
    }

    @Test
    void given_aPreparedGroup_when_copied_then_theCopyIsPreparedToo()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup(twoTriangles());
        group.prepareAccelerationStructures(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
        Ray ray = new Ray(new Vector3Dd(0.2, 0.2, 5), new Vector3Dd(0, 0, -1));
        double[] bounds = new double[6];

        // Action
        TriangleMeshGroup copy = new TriangleMeshGroup(group);
        group.setMeshes(new ArrayList<>());

        // Assert
        assertThat(group.getMeshes()).isEmpty();
        assertThat(group.getPreparedMinMax(bounds)).isFalse();
        assertThat(copy.getMeshes()).hasSize(2);
        assertThat(copy.getArrayAllocator()).isSameAs(group.getArrayAllocator());
        assertThat(copy.getMeshHierarchy()).isNotNull();
        assertThat(copy.getPreparedMinMax(bounds)).isTrue();
        assertThat(bounds).containsExactly(0, 0, 0, 1, 1, 1);
        RayHit hit = new RayHit();
        assertThat(copy.doIntersectionFirstHit(ray, hit)).isTrue();
        assertThat(hit.getMeshIndex()).isEqualTo(1);
        assertThat(hit.getHitDistance()).isCloseTo(4, within(1e-12));
    }

    @Test
    void given_aGroup_when_measured_then_itHasTheSizeOfItsMeshes()
    {
        // 1. Arrange
        ArrayList<TriangleMesh> meshes = twoTriangles();
        TriangleMeshGroup empty = new TriangleMeshGroup();
        TriangleMeshGroup group = new TriangleMeshGroup();
        group.setMeshes(meshes);
        int meshSize = meshes.get(0).getSizeInBytes();

        // Action
        int size = group.getSizeInBytes() - empty.getSizeInBytes();

        // Assert
        // And a pointer to each one, of up to 8 bytes
        assertThat(size).isGreaterThan(2*meshSize).isLessThanOrEqualTo(2*(meshSize + 8));
        assertThat(group.toString()).isEqualTo("TriangleMeshGroup < #Mesh: 2 >");
        TriangleMeshGroup exported = group.exportToTriangleMeshGroup();
        assertThat(exported).isNotSameAs(group);
        assertThat(exported.getMeshes()).hasSize(2);
        assertThat(exported.toString()).isEqualTo(group.toString());
    }

    @Test
    void given_aPoint_when_testingContainment_then_itIsInTheLimitOfAnyMesh()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup(twoTriangles());

        // Action / Assert
        assertThat(group.doContainmentTest(new Vector3Dd(0.2, 0.2, 0), 0.01)).isEqualTo(Geometry.LIMIT);
        assertThat(group.doContainmentTest(new Vector3Dd(0.2, 0.2, 1), 0.01)).isEqualTo(Geometry.LIMIT);
        assertThat(group.doContainmentTest(new Vector3Dd(0.2, 0.2, 0.5), 0.01)).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_aHit_when_itsDetailIsAsked_then_itIsTheOneOfItsMesh()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup(twoTriangles());
        Ray ray = new Ray(new Vector3Dd(0.2, 0.3, 5), new Vector3Dd(0, 0, -1));
        RayHit hit = new RayHit();
        RayHit withoutMesh = new RayHit();
        assertThat(group.doIntersectionFirstHit(ray, hit)).isTrue();

        // Action
        group.doExtraInformation(ray, 4, hit);
        group.doExtraInformation(ray, 4, withoutMesh);

        // Assert
        assertThat(hit.getMeshIndex()).isEqualTo(1);
        assertThat(hit.getPoint().subtract(new Vector3Dd(0.2, 0.3, 1)).length()).isLessThan(1e-12);
        assertThat(hit.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isLessThan(1e-12);
        assertThat(withoutMesh.getMeshIndex()).isEqualTo(1);
        assertThat(withoutMesh.getPoint().subtract(hit.getPoint()).length()).isLessThan(1e-12);
    }
}
