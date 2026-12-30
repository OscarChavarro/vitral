package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.assignMeshArrays;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildSoup;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.randomRay;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayHitTest.cpp`;
each test method has the name of its cpp test.
*/
class RayHitTest
{
    // Many small meshes, as an OBJ file split in groups: the top level hierarchy
    // must give the hit of the linear loop over the meshes (mesh, triangle,
    // point, normal), including meshes sharing an edge.
    // P1b of the shared memory plan: with the primitive of the first-hit query
    // in the RayHit, doExtraInformation tests only that triangle of that mesh
    // and gives the data of the full search, bit for bit; a primitive it can
    // not use (out of range) makes it search again.
    @Test
    void KnownPrimitiveGivesTheSameSurfaceData()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup();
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
            mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);
            group.addMesh(mesh);
        }
        group.prepareAccelerationStructures(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(11);
        int hits = 0;

        // Action / Assert
        for ( int k = 0; k < 2000; k++ ) {
            final Ray ray = randomRay(random, k);
            RayHit first = new RayHit();
            if ( !group.doIntersectionFirstHit(ray, first) ) {
                continue;
            }
            assertThat(first.getRay()).isNotNull();
            final double t = first.getRay().getT();

            RayHit searched = new RayHit();
            group.doExtraInformation(ray, t, searched);
            RayHit known = new RayHit();
            known.setMeshIndex(first.getMeshIndex());
            known.setTriangleIndex(first.getTriangleIndex());
            group.doExtraInformation(ray, t, known);
            RayHit unusable = new RayHit();
            unusable.setMeshIndex(first.getMeshIndex());
            unusable.setTriangleIndex(1000000);
            group.doExtraInformation(ray, t, unusable);

            assertThat(searched.getRay()).isNotNull();
            hits++;
            for ( RayHit other : new RayHit[] {known, unusable} ) {
                assertThat(other.getRay()).as("ray " + k).isNotNull();
                expectEq(searched.getMeshIndex(), other.getMeshIndex(), "ray " + k);
                expectEq(searched.getTriangleIndex(), other.getTriangleIndex(), "ray " + k);
                expectEq(searched.getRay().getT(), other.getRay().getT(), "ray " + k);
                expectEq(searched.getPoint(), other.getPoint(), "ray " + k);
                expectEq(searched.getNormal(), other.getNormal(), "ray " + k);
                expectEq(searched.getTangent(), other.getTangent(), "ray " + k);
                expectEq(searched.getU(), other.getU(), "ray " + k);
                expectEq(searched.getV(), other.getV(), "ray " + k);
                expectEq(searched.getMaterialIndex(), other.getMaterialIndex(), "ray " + k);
            }
            expectEq(first.getMeshIndex(), searched.getMeshIndex(), "ray " + k);
            expectEq(first.getTriangleIndex(), searched.getTriangleIndex(), "ray " + k);
        }

        // Assert
        expectGt(hits, 300);
    }

    // The identity of a hit (P1 of the shared memory plan): the hit carries its
    // triangle, so two queries over one mesh never see each other's result.
    @Test
    void CarriesTheHitPrimitive()
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildGrid(10, positions, indexes);
        assignMeshArrays(mesh, positions, indexes);
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        RayHit fresh = new RayHit();

        final Ray first = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        final Ray second = new Ray(new Vector3Dd(-0.83, 0.71, 2), new Vector3Dd(0, 0, -1));
        RayHit firstHit = new RayHit();
        RayHit secondHit = new RayHit();

        // The second query left the first result as it was
        RayHit again = new RayHit();

        // Action
        final boolean firstHitFound = mesh.doIntersectionFirstHit(first, firstHit);
        final boolean secondHitFound = mesh.doIntersectionFirstHit(second, secondHit);
        final boolean thirdHitFound = mesh.doIntersectionFirstHit(first, again);

        // Assert
        expectEq(-1, fresh.getMeshIndex(), "fresh mesh");
        expectEq(-1, fresh.getTriangleIndex(), "fresh triangle");
        assertThat(firstHitFound).isTrue();
        assertThat(secondHitFound).isTrue();
        expectTrue(firstHit.getTriangleIndex() >= 0);
        expectTrue(secondHit.getTriangleIndex() >= 0);
        expectTrue(firstHit.getTriangleIndex() != secondHit.getTriangleIndex());
        expectEq(-1, firstHit.getMeshIndex(), "a mesh is not a group member");
        assertThat(thirdHitFound).isTrue();
        expectEq(firstHit.getTriangleIndex(), again.getTriangleIndex(), "again");

        // Action
        RayHit copy = new RayHit();
        copy.clone(firstHit);

        // Assert
        expectEq(firstHit.getTriangleIndex(), copy.getTriangleIndex(), "clone");

        // Action
        copy.resetForDistanceOnly();
        again.clear();

        // Assert
        expectEq(-1, copy.getTriangleIndex(), "resetForDistanceOnly");
        expectEq(-1, again.getTriangleIndex(), "clear");

        // Action
        final Ray miss = new Ray(new Vector3Dd(50, 50, 2), new Vector3Dd(0, 0, -1));
        final boolean fourthHitFound = mesh.doIntersectionFirstHit(miss, firstHit);

        // Assert
        assertThat(fourthHitFound).isFalse();
        expectEq(-1, firstHit.getTriangleIndex(), "miss");
    }
}
