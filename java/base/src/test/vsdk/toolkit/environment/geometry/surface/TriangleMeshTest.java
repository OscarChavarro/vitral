package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationStructure;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.assignMeshArrays;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshTest.cpp`;
each test method has the name of its cpp test.
*/
class TriangleMeshTest
{
    @Test
    void AccelerationStructureIsPreparedCopiedAndReleased()
        throws CloneNotSupportedException
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();
        ArrayList<Double> positions = new ArrayList<>();
        ArrayList<Integer> indexes = new ArrayList<>();
        buildGrid(10, positions, indexes);
        assignMeshArrays(mesh, positions, indexes);

        final Ray ray = new Ray(new Vector3Dd(0.31, -0.27, 2), new Vector3Dd(0, 0, -1));
        RayHit bruteHit = new RayHit();

        // Action
        final boolean bruteHitHitFound = mesh.doIntersectionFirstHit(ray, bruteHit);

        // Assert
        expectTrue(mesh.getAccelerationStructure() == null);
        assertThat(bruteHitHitFound).isTrue();

        // Action
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        final TriangleAccelerationStructure built = mesh.getAccelerationStructure();
        assertThat(built).isNotNull();

        // Action
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        expectTrue(mesh.getAccelerationStructure() == built);  // not rebuilt

        // Action
        double[] prepared = new double[6];
        final boolean firstPreparedMinMaxAvailable = mesh.getPreparedMinMax(prepared);
        double[] walked = mesh.getMinMax();

        RayHit acceleratedHit = new RayHit();
        final boolean acceleratedHitHitFound = mesh.doIntersectionFirstHit(ray, acceleratedHit);

        TriangleMesh copy = mesh.clone();

        // Assert
        assertThat(firstPreparedMinMaxAvailable).isTrue();
        for ( int i = 0; i < 6; i++ ) expectEq(walked[i], prepared[i], "" + i);
        assertThat(acceleratedHitHitFound).isTrue();
        expectEq(bruteHit.getPoint(), acceleratedHit.getPoint());
        expectEq(bruteHit.getNormal(), acceleratedHit.getNormal());
        assertThat(copy.getAccelerationStructure()).isNotNull();
        expectTrue(copy.getAccelerationStructure() != built);  // deep copy

        // Action
        mesh.initTriangleArrays(0);  // a mutator releases it

        // Assert
        expectTrue(mesh.getAccelerationStructure() == null);

        // Action
        final boolean secondPreparedMinMaxAvailable = mesh.getPreparedMinMax(prepared);
        copy.prepareAccelerationStructure(TriangleMeshAccelerationMethod.BRUTE_FORCE);

        // Assert
        expectFalse(secondPreparedMinMaxAvailable);
        expectTrue(copy.getAccelerationStructure() == null);
    }

    @Test
    void OrderedCrossingsCarryFaceAndFirstHitDetails()
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(6);
        double[] positions = mesh.getVertexPositions();
        final double[] values = {0,0,0, 1,0,0, 0,1,0, 0,0,2, 1,0,2, 0,1,2};
        for ( int i = 0; i < 18; ++i ) positions[i] = values[i];
        mesh.initTriangleArrays(2);
        mesh.setTriangleAt(0, new Triangle(0,1,2));
        mesh.setTriangleAt(1, new Triangle(3,4,5));
        mesh.initVertexUvsArray();
        double[] uv = mesh.getVertexUvs();
        uv[6]=0;
        uv[7]=0;
        uv[8]=1;
        uv[9]=0;
        uv[10]=0;
        uv[11]=1;
        final Ray ray = Ray.fromAffine(new Vector3Dd(0.25,0.25,4), new Vector3Dd(0,0,-1));
        final RayCrossingQuery query = new RayCrossingQuery(2,4);
        RayCrossingTestCollector events = new RayCrossingTestCollector();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        final RayCrossingSupport crossingSupport = mesh.emitRayCrossings(ray, query, events);
        final RayFirstHitStatus firstHitStatus = mesh.queryFirstHit(ray, query, hit, boundary);

        // Assert
        RayBoundary copied = new RayBoundary(boundary);
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(events.roots).hasSize(2);
        expectDoubleEq(2, events.roots.get(0));
        expectDoubleEq(4, events.roots.get(1));
        assertThat(events.surfaceIndices.get(0)).isEqualTo(1);
        assertThat(events.surfaceIndices.get(1)).isEqualTo(0);
        assertThat(events.geometries.get(0)).isSameAs(mesh);
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(2, hit.getPoint().z());
        expectDoubleEq(1, hit.getNormal().z());
        expectDoubleEq(0.25, hit.getU());
        expectDoubleEq(0.25, hit.getV());
        assertThat(boundary.getSurfaceIndex()).isEqualTo(1);
        assertThat(boundary.getGeometry()).isSameAs(mesh);
        assertThat(hit.getAvailableDetailMask())
            .isEqualTo(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV);
        assertThat(copied.getSurfaceIndex()).isEqualTo(1);

        // Action
        RayBoundary assigned = new RayBoundary();
        assigned.assign(copied);

        // Assert
        assertThat(assigned.getSurfaceIndex()).isEqualTo(1);

        // Action
        RayHit deferred = new RayHit(RayHit.DETAIL_NORMAL | RayHit.DETAIL_UV, false);
        final RayFirstHitStatus secondHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);
        boundary.setNormalReversed(true);

        // Assert
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(1, deferred.getNormal().z());
        expectDoubleEq(0.25, deferred.getU());
        expectDoubleEq(0.25, deferred.getV());

        // Action
        final RayFirstHitStatus thirdHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);
        boundary.setSurfaceIndex(99);

        // Assert
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(-1, deferred.getNormal().z());

        // Action
        final RayFirstHitStatus fourthHitStatus = mesh.querySurfaceDetail(ray, boundary, deferred);
        final RayFirstHitStatus fifthHitStatus =
            mesh.queryFirstHit(ray, new RayCrossingQuery(2.1,3.9), hit, boundary);

        // Assert
        assertThat(fourthHitStatus).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(deferred.hasHitDistance()).isFalse();
        assertThat(fifthHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(hit.hasHitDistance()).isFalse();
        assertThat(boundary.getSurfaceIndex()).isEqualTo(-1);
    }

    @Test
    void CoplanarityInvalidMeshAndEmptyAreExplicit()
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(6);
        double[] positions = mesh.getVertexPositions();
        final double[] values = {0,0,0, 1,0,0, 0,1,0, 0.25,0,0, 0.25,1,0, 0.25,0,1};
        for ( int i = 0; i < 18; ++i ) positions[i] = values[i];
        mesh.initTriangleArrays(2);
        mesh.setTriangleAt(0, new Triangle(0,1,2));
        mesh.setTriangleAt(1, new Triangle(3,4,5));
        final Ray ray = Ray.fromAffine(new Vector3Dd(0.25,0.25,2), new Vector3Dd(0,0,-1));
        RayCrossingTestCollector events = new RayCrossingTestCollector();

        // Action
        final RayCrossingSupport firstCrossingSupport =
            mesh.emitRayCrossings(ray, new RayCrossingQuery(0,4), events);
        final RayFirstHitStatus firstHitStatus =
            mesh.queryFirstHit(ray, new RayCrossingQuery(0,4), null);
        mesh.getTriangleIndexes()[4] = 999;

        // Assert
        assertThat(firstCrossingSupport).isEqualTo(RayCrossingSupport.Indeterminate);
        assertThat(events.roots).isEmpty();
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Indeterminate);

        // Action
        final RayCrossingSupport secondCrossingSupport =
            mesh.emitRayCrossings(ray, new RayCrossingQuery(0,4), events);
        GeometryBounds bounds = new GeometryBounds();
        mesh.getBounds(bounds);
        TriangleMesh empty = new TriangleMesh();
        final RayCrossingSupport thirdCrossingSupport =
            empty.emitRayCrossings(ray, new RayCrossingQuery(0,4), events);
        final RayFirstHitStatus secondHitStatus = empty.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd()), new RayCrossingQuery(0,4), null);
        final RayFirstHitStatus thirdHitStatus =
            empty.queryFirstHit(ray, new RayCrossingQuery(0,4,0.01), null);

        // Assert
        assertThat(secondCrossingSupport).isEqualTo(RayCrossingSupport.Indeterminate);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
        assertThat(thirdCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Unsupported);
    }

    /**
    Java has no material ownership flag (`setOwnsMaterials`): the garbage
    collector owns the materials. An absent material table (null) is the
    Java form of the cpp empty list.
    */
    @Test
    void MathematicalCopyDoesNotBorrowOwnedAppearance()
    {
        // 1. Arrange
        TriangleMesh copied = null;

        // Action / Assert
        {
            TriangleMesh original = new TriangleMesh();
            original.initVertexPositionsArray(3);
            double[] positions = original.getVertexPositions();
            final double[] values = {0,0,0, 1,0,0, 0,1,0};
            for ( int i = 0; i < 9; ++i ) positions[i] = values[i];
            original.initTriangleArrays(1);
            original.setTriangleAt(0, new Triangle(0,1,2));
            SimpleMaterial[] materials = {new SimpleMaterial()};
            original.setMaterials(materials);
            copied = (TriangleMesh)original.copyGeometry();
            assertThat(copied).isNotNull();
            assertThat(copied.getMaterials() == null || copied.getMaterials().length == 0).isTrue();
        }

        // Action
        RayBoundary boundary = new RayBoundary();
        final RayFirstHitStatus hitStatus = copied.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(0.25,0.25,1), new Vector3Dd(0,0,-1)),
            new RayCrossingQuery(0,2), null, boundary);

        // Assert
        assertThat(hitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getGeometry()).isSameAs(copied);
    }
}
