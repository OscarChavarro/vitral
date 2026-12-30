package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/InfinitePlaneTest.cpp`;
each test method has the name of its cpp test.
*/
class InfinitePlaneTest
{
    @Test
    void SurfaceQueryPreservesAffineParameterAndDetail()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(2,0,0,-2);
        final Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        final RayCrossingSupport crossingSupport =
            plane.emitRayCrossings(ray, new RayCrossingQuery(0,4), crossings);
        final RayFirstHitStatus firstHitStatus =
            plane.queryFirstHit(ray, new RayCrossingQuery(2,2), hit, boundary);

        // Assert
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots).hasSize(1);
        expectDoubleEq(2, crossings.roots.get(0));
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Unclassified);
        assertThat(crossings.geometries.get(0)).isSameAs(plane);
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());
        assertThat(boundary.getGeometry()).isSameAs(plane);
        assertThat(hit.getAvailableDetailMask()).isEqualTo(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        final RayFirstHitStatus secondHitStatus =
            plane.queryFirstHit(ray, new RayCrossingQuery(0,1), hit);
        RaySolidClassification solid = new RaySolidClassification();
        final RaySolidQueryStatus status = plane.classifyRay(ray, new RayCrossingQuery(0,4), solid);
        final GeometryContainment containment = plane.classifyPoint(new Vector3Dd(), 0);

        // Assert
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(hit.hasHitDistance()).isFalse();
        assertThat(status).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(containment).isEqualTo(GeometryContainment.Unsupported);
    }

    @Test
    void ParallelCoincidentDegenerateAndBoundsAreExplicit()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(1,0,0,0);
        RayCrossingTestCollector events = new RayCrossingTestCollector();
        final Ray parallel = Ray.fromAffine(new Vector3Dd(1,0,0), new Vector3Dd(0,1,0));
        final Ray coincident = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(0,1,0));

        // Action
        final RayCrossingSupport parallelCrossingSupport =
            plane.emitRayCrossings(parallel, new RayCrossingQuery(0,4), events);

        // Assert
        assertThat(parallelCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(events.roots).isEmpty();

        // Action
        final RayCrossingSupport coincidentCrossingSupport =
            plane.emitRayCrossings(coincident, new RayCrossingQuery(0,4), events);
        InfinitePlane invalid = new InfinitePlane(0,0,0,1);
        final RayFirstHitStatus firstHitStatus =
            invalid.queryFirstHit(parallel, new RayCrossingQuery(0,4), null);
        InfinitePlane tiny = new InfinitePlane(1e-200,0,0,0);
        final RayFirstHitStatus secondHitStatus =
            tiny.queryFirstHit(parallel, new RayCrossingQuery(0,4), null);
        InfinitePlane shallow = new InfinitePlane(1e-100,0,0,1);
        final RayFirstHitStatus thirdHitStatus = shallow.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1e-250,1,0)), new RayCrossingQuery(0,4), null);
        GeometryBounds bounds = new GeometryBounds();
        plane.getBounds(bounds);

        // Assert
        assertThat(coincidentCrossingSupport).isEqualTo(RayCrossingSupport.Indeterminate);
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Indeterminate);
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Indeterminate);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unbounded);

        // Action
        invalid.getBounds(bounds);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);

        // Action
        Geometry copy = plane.copyGeometry();

        // Assert
        assertThat(copy).isNotNull();

        // Action
        plane.setD(-5);
        final RayFirstHitStatus fourthHitStatus = copy.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(-2,0,0), new Vector3Dd(1,0,0)), new RayCrossingQuery(2,2), null);
        double[] depth = {0};
        final RayFirstHitStatus fifthHitStatus =
            InfinitePlane.intersectionDepth(0.001, 0.0005, 0.001, 0, 10, false, depth);
        final RayFirstHitStatus sixthHitStatus =
            InfinitePlane.intersectionDepth(0.001, 0.001, 0.001, 0, 10, false, depth);

        // Assert
        assertThat(fourthHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(fifthHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(sixthHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(1, depth[0]);
    }

    @Test
    void given_aBoundary_when_itsDetailIsAsked_then_itIsTheOneOfThePlane()
    {
        // 1. Arrange
        final InfinitePlane plane = new InfinitePlane(0, 0, 1, -2);
        final InfinitePlane other = new InfinitePlane(0, 0, 1, -2);
        final Ray ray = Ray.fromAffine(new Vector3Dd(1, 1, 6), new Vector3Dd(0, 0, -2));
        RayBoundary boundary = new RayBoundary();
        RayBoundary reversed = new RayBoundary();
        RayBoundary outside = new RayBoundary();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayHit reversedHit = new RayHit(RayHit.DETAIL_NORMAL, true);
        final RayCrossingQuery query = new RayCrossingQuery(0, 10);
        assertThat(plane.queryFirstHit(ray, query, null, boundary)).isEqualTo(RayFirstHitStatus.Hit);
        plane.queryFirstHit(ray, query, null, reversed);
        plane.queryFirstHit(ray, query, null, outside);
        reversed.setNormalReversed(!boundary.isNormalReversed());
        outside.setT(3);

        // Action
        final RayFirstHitStatus status = plane.querySurfaceDetail(ray, boundary, hit);
        final RayFirstHitStatus reversedStatus = plane.querySurfaceDetail(ray, reversed, reversedHit);

        // Assert
        assertThat(status).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(2, hit.getHitDistance());
        assertThat(hit.getPoint().subtract(new Vector3Dd(1, 1, 2)).length()).isLessThan(1e-12);
        expectDoubleEq(1, hit.getNormal().length());
        assertThat(reversedStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(2, reversedHit.getRay().getT());
        assertThat(reversedHit.getNormal().add(hit.getNormal()).length()).isLessThan(1e-12);
        assertThat(other.querySurfaceDetail(ray, boundary, hit)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(hit.hasHitDistance()).isFalse();
        assertThat(plane.querySurfaceDetail(ray, boundary, null)).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(plane.querySurfaceDetail(ray, outside, hit)).isEqualTo(RayFirstHitStatus.Miss);
    }
}
