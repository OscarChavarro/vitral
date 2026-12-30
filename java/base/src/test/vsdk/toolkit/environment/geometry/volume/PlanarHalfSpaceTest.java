package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.GeometryQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RayInstanceStep;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpaceTest.cpp`;
each test method has the name of its cpp test.
*/
class PlanarHalfSpaceTest
{
    @Test
    void ReflectedInstanceKeepsBoundaryAndInterior()
    {
        // 1. Arrange
        PlanarHalfSpace half = new PlanarHalfSpace(1,0,0,-1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(half);
        body.setScale(new Vector3Dd(-2,3,1));
        final Ray ray = Ray.fromAffine(new Vector3Dd(-4,0,0), new Vector3Dd(1,0,0));
        GeometryQueryWorkspace workspace = new GeometryQueryWorkspace();

        // Action
        final RaySolidQueryStatus status =
            body.classifyRay(ray, new RayCrossingQuery(0,5), workspace.solidResult());
        RayInstanceStep step = new RayInstanceStep();
        final boolean instanceFound =
            workspace.solidResult().getBoundaries().get(0).getInstance(0, step);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(1, workspace.solidResult().getBoundaries().size());
        expectDoubleEq(2, workspace.solidResult().getBoundaries().get(0).getT());
        expectEq(half, workspace.solidResult().getBoundaries().get(0).getGeometry());
        expectEq(2, workspace.solidResult().getInsideSegments().size());
        expectFalse(workspace.solidResult().getInsideSegments().get(0));
        expectTrue(workspace.solidResult().getInsideSegments().get(1));
        expectTrue(instanceFound);
        expectEq(body, step.getInstance());
    }

    @Test
    void DeferredDetailPreservesLeafAndOrientation()
    {
        // 1. Arrange
        PlanarHalfSpace solid = new PlanarHalfSpace(2,0,0,-4);
        final Ray ray=Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0));
        RayBoundary boundary = new RayBoundary();

        // Action
        final RayFirstHitStatus firstHitStatus =
            solid.queryFirstHit(ray,new RayCrossingQuery(0,10),null,boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectEq(solid, boundary.getGeometry());
        expectDoubleEq(5, boundary.getT());

        // Action
        boundary.setNormalReversed(true);
        RayHit detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL,false);
        final RayFirstHitStatus secondHitStatus = solid.querySurfaceDetail(ray,boundary,detail);

        // Assert
        expectEq(RayFirstHitStatus.Hit, secondHitStatus);
        expectDoubleEq(2, detail.getPoint().x());
        expectDoubleEq(-1, detail.getNormal().x());
    }

    @Test
    void ContainmentBoundsAndIndependentCopy()
    {
        // 1. Arrange
        PlanarHalfSpace half = new PlanarHalfSpace(2,0,0,-2);
        PlanarHalfSpace invalid = new PlanarHalfSpace(0,0,0,1);
        PlanarHalfSpace tiny = new PlanarHalfSpace(1e-200,0,0,0);
        PlanarHalfSpace shallow = new PlanarHalfSpace(1e-100,0,0,0);
        GeometryBounds bounds = new GeometryBounds();

        // Action
        GeometryContainment firstContainment = half.classifyPoint(new Vector3Dd(0,0,0), 0);
        GeometryContainment secondContainment = half.classifyPoint(new Vector3Dd(1,0,0), 0);
        GeometryContainment thirdContainment = half.classifyPoint(new Vector3Dd(1.05,0,0), 0.1);
        GeometryContainment fourthContainment = half.classifyPoint(new Vector3Dd(1.2,0,0), 0.1);
        GeometryContainment fifthContainment = half.classifyPoint(new Vector3Dd(), -1);
        GeometryContainment sixthContainment = invalid.classifyPoint(new Vector3Dd(), 0);
        GeometryContainment seventhContainment = tiny.classifyPoint(new Vector3Dd(), 0);
        GeometryContainment eighthContainment = shallow.classifyPoint(new Vector3Dd(1e-250,0,0), 0);
        half.getBounds(bounds);

        // Assert
        assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(secondContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(thirdContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(fourthContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(fifthContainment).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(sixthContainment).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(seventhContainment).isEqualTo(GeometryContainment.Indeterminate);
        assertThat(eighthContainment).isEqualTo(GeometryContainment.Indeterminate);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unbounded);

        // Action
        Geometry copy = half.copyGeometry();
        GeometryContainment ninthContainment = copy.classifyPoint(new Vector3Dd(), 0);

        // Assert
        assertThat(copy).isNotNull();
        assertThat(ninthContainment).isEqualTo(GeometryContainment.Inside);
    }

    @Test
    void OrderedCrossingAndEndpointStates()
    {
        // 1. Arrange
        PlanarHalfSpace half = new PlanarHalfSpace(2,0,0,-2);
        final Ray leaving = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();
        RaySolidClassification solid = new RaySolidClassification();
        RayCrossingTestCollector opposite = new RayCrossingTestCollector();

        // Action
        final RayCrossingSupport leavingCrossingSupport =
            half.emitRayCrossings(leaving, new RayCrossingQuery(0,4), crossings);
        final RayFirstHitStatus hitStatus =
            half.queryFirstHit(leaving, new RayCrossingQuery(2,2), hit, boundary);
        final RaySolidQueryStatus leavingStatus =
            half.classifyRay(leaving, new RayCrossingQuery(2,4), solid);
        final Ray entering = Ray.fromAffine(new Vector3Dd(3,0,0), new Vector3Dd(-2,0,0));
        final RayCrossingSupport enteringCrossingSupport =
            half.emitRayCrossings(entering, new RayCrossingQuery(0,4), opposite);

        // Assert
        assertThat(leavingCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots).hasSize(1);
        expectDoubleEq(2, crossings.roots.get(0));
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Leaving);
        assertThat(crossings.geometries.get(0)).isSameAs(half);
        assertThat(hitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(boundary.getGeometry()).isSameAs(half);
        expectDoubleEq(1, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());
        assertThat(leavingStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getBoundaries()).hasSize(1);
        assertThat(solid.getInsideSegments()).hasSize(2);
        assertThat(solid.getInsideSegments().get(0)).isTrue();
        assertThat(solid.getInsideSegments().get(1)).isFalse();
        assertThat(enteringCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(opposite.roots).hasSize(1);
        expectDoubleEq(1, opposite.roots.get(0));
        assertThat(opposite.kinds.get(0)).isEqualTo(RayCrossingKind.Entering);

        // Action
        final RaySolidQueryStatus enteringStatus =
            half.classifyRay(entering, new RayCrossingQuery(1,4), solid);

        // Assert
        assertThat(enteringStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(2);
        assertThat(solid.getInsideSegments().get(0)).isFalse();
        assertThat(solid.getInsideSegments().get(1)).isTrue();
    }

    @Test
    void ParallelAndClippedIntervalsRemainDistinct()
    {
        // 1. Arrange
        PlanarHalfSpace half = new PlanarHalfSpace(1,0,0,0);
        RaySolidClassification solid = new RaySolidClassification();

        // Action
        RaySolidQueryStatus firstStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(-1,0,0), new Vector3Dd(0,1,0)), new RayCrossingQuery(0,4), solid);

        // Assert
        assertThat(firstStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(1);
        assertThat(solid.getInsideSegments().get(0)).isTrue();

        // Action
        RaySolidQueryStatus secondStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(1,0,0), new Vector3Dd(0,1,0)), new RayCrossingQuery(0,4), solid);

        // Assert
        assertThat(secondStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(1);
        assertThat(solid.getInsideSegments().get(0)).isFalse();

        // Action
        RaySolidQueryStatus thirdStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(0,1,0)), new RayCrossingQuery(0,4), solid);

        // Assert
        assertThat(thirdStatus).isEqualTo(RaySolidQueryStatus.Indeterminate);
        assertThat(solid.getInsideSegments()).isEmpty();

        // Action
        RaySolidQueryStatus fourthStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(1,0,0)), new RayCrossingQuery(0,2), solid);

        // Assert
        assertThat(fourthStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(1);
        assertThat(solid.getInsideSegments().get(0)).isTrue();
        assertThat(solid.getBoundaries()).isEmpty();
    }
}
