package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/QuadricSurfaceTest.cpp`;
each test method has the name of its cpp test.
*/
class QuadricSurfaceTest
{
    @Test
    void EllipsoidAndParaboloidUseAffineRoots()
    {
        // 1. Arrange
        QuadricSurface ellipsoid = new QuadricSurface(new Vector3Dd(1,4,9), new Vector3Dd(), new Vector3Dd(), -1);
        final Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();
        RayHit deferred = new RayHit(RayHit.DETAIL_NORMAL, false);

        // Action
        final RayFirstHitStatus firstHitStatus =
            ellipsoid.queryFirstHit(ray, new RayCrossingQuery(0,10), hit, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectDoubleEq(1, boundary.getT());
        expectEq(ellipsoid, boundary.getGeometry());
        expectDoubleEq(-1, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());

        // Action
        boundary.setNormalReversed(true);
        final RayFirstHitStatus secondHitStatus = ellipsoid.querySurfaceDetail(ray, boundary, deferred);

        // Assert
        expectEq(RayFirstHitStatus.Hit, secondHitStatus);
        expectDoubleEq(1, deferred.getNormal().x());

        // Action
        RayCrossingTestCollector events = new RayCrossingTestCollector();
        final RayCrossingSupport ellipsoidCrossingSupport =
            ellipsoid.emitRayCrossings(ray, new RayCrossingQuery(0,10), events);
        final GeometryContainment containment = ellipsoid.classifyPoint(new Vector3Dd(),0);

        // Assert
        expectEq(RayCrossingSupport.Supported, ellipsoidCrossingSupport);
        expectEq(2, events.roots.size());
        expectDoubleEq(1, events.roots.get(0));
        expectDoubleEq(2, events.roots.get(1));
        expectEq(GeometryContainment.Inside, containment);

        // Action
        QuadricSurface paraboloid = new QuadricSurface(new Vector3Dd(1,1,0), new Vector3Dd(), new Vector3Dd(0,0,-1), 0);
        final Ray vertical=Ray.fromAffine(new Vector3Dd(1,0,3), new Vector3Dd(0,0,-2));
        final RayFirstHitStatus thirdHitStatus =
            paraboloid.queryFirstHit(vertical,new RayCrossingQuery(0,10),hit,boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, thirdHitStatus);
        expectDoubleEq(1, boundary.getT());

        // Action
        RayCrossingTestCollector verticalEvents = new RayCrossingTestCollector();
        final RayCrossingSupport paraboloidCrossingSupport =
            paraboloid.emitRayCrossings(vertical, new RayCrossingQuery(0,10), verticalEvents);

        // Assert
        expectEq(RayCrossingSupport.Supported, paraboloidCrossingSupport);
        expectEq(1, verticalEvents.roots.size());
        expectEq(RayCrossingKind.Leaving, verticalEvents.kinds.get(0));

        // Action
        QuadricSurface plane = new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(0,0,1), 0);
        final RayFirstHitStatus fourthHitStatus = plane.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(),new Vector3Dd(1,0,0)), new RayCrossingQuery(0,10), hit, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Indeterminate, fourthHitStatus);
    }

    @Test
    void SolidIntervalsHandleEllipsoidsComplementsAndClipping()
    {
        // 1. Arrange
        QuadricSurface solid = new QuadricSurface(new Vector3Dd(1,1,1), new Vector3Dd(), new Vector3Dd(), -1);
        QuadricSurface complement = new QuadricSurface(new Vector3Dd(-1,-1,-1), new Vector3Dd(), new Vector3Dd(), 1);
        final Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        final RaySolidQueryStatus firstStatus =
            solid.classifyRay(ray,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, firstStatus);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        expectDoubleEq(4, result.getBoundaries().get(1).getT());
        expectEq(solid, result.getBoundaries().get(0).getGeometry());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));

        // Action
        final RaySolidQueryStatus secondStatus =
            complement.classifyRay(ray,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, secondStatus);
        expectEq(3, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));
        expectFalse(result.getInsideSegments().get(1));
        expectTrue(result.getInsideSegments().get(2));

        // Action
        final RaySolidQueryStatus thirdStatus =
            solid.classifyRay(ray,new RayCrossingQuery(2.5,3.5),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, thirdStatus);
        expectEq(0, result.getBoundaries().size());
        expectEq(1, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));

        // Action
        final RaySolidQueryStatus fourthStatus =
            solid.classifyRay(ray,new RayCrossingQuery(2,4),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, fourthStatus);
        expectEq(3, result.getInsideSegments().size());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
    }

    @Test
    void SolidIntervalsHandleLinearTangencyAndCoincidence()
    {
        // 1. Arrange
        QuadricSurface paraboloid = new QuadricSurface(new Vector3Dd(1,1,0), new Vector3Dd(), new Vector3Dd(0,0,-1), 0);
        RaySolidClassification result = new RaySolidClassification();
        final Ray vertical=Ray.fromAffine(new Vector3Dd(1,0,3),new Vector3Dd(0,0,-2));
        QuadricSurface sphere = new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1);
        QuadricSurface inverse = new QuadricSurface(new Vector3Dd(-1,-1,-1),new Vector3Dd(),new Vector3Dd(),1);

        // Action
        final RaySolidQueryStatus paraboloidStatus =
            paraboloid.classifyRay(vertical,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, paraboloidStatus);
        expectEq(1, result.getBoundaries().size());
        expectEq(2, result.getInsideSegments().size());
        expectDoubleEq(1, result.getBoundaries().get(0).getT());
        expectTrue(result.getInsideSegments().get(0));
        expectFalse(result.getInsideSegments().get(1));

        // Action
        final Ray tangent=Ray.fromAffine(new Vector3Dd(-3,1,0),new Vector3Dd(1,0,0));
        final RaySolidQueryStatus sphereStatus =
            sphere.classifyRay(tangent,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, sphereStatus);
        expectEq(0, result.getBoundaries().size());
        expectEq(1, result.getInsideSegments().size());
        expectFalse(result.getInsideSegments().get(0));

        // Action
        final RaySolidQueryStatus inverseStatus =
            inverse.classifyRay(tangent,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, inverseStatus);
        expectEq(1, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));

        // Action
        QuadricSurface plane = new QuadricSurface(new Vector3Dd(),new Vector3Dd(),new Vector3Dd(0,0,1),0);
        final RaySolidQueryStatus planeStatus = plane.classifyRay(
            Ray.fromAffine(new Vector3Dd(),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, planeStatus);
        expectEq(0, result.getInsideSegments().size());
        expectEq(0, result.getBoundaries().size());
    }

    @Test
    void SolidIntervalsPreserveAffineInstanceProvenance()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        QuadricSurface quadric= new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1);
        body.setGeometry(quadric);
        body.setPosition(new Vector3Dd(3,0,0));
        body.setScale(new Vector3Dd(2,1,1));
        final Ray ray = Ray.fromAffine(new Vector3Dd(-1,0,0),new Vector3Dd(2,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        final RaySolidQueryStatus status = body.classifyRay(ray,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, result.getBoundaries().size());
        expectDoubleEq(1, result.getBoundaries().get(0).getT());
        expectDoubleEq(3, result.getBoundaries().get(1).getT());
        expectEq(quadric, result.getBoundaries().get(0).getGeometry());
        expectEq(1, result.getBoundaries().get(0).getInstanceCount());
    }

    @Test
    void FiniteBoundsEncloseShiftedMixedEllipsoid()
    {
        // 1. Arrange
        QuadricSurface quadric = new QuadricSurface(new Vector3Dd(2,2,4),new Vector3Dd(2,0,0),new Vector3Dd(0,6,-4),-2);
        GeometryBounds bounds = new GeometryBounds();
        final double extent=Math.sqrt(6.0);

        // Action
        quadric.getBounds(bounds);

        // Assert
        double[] legacy=quadric.getMinMax();
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectNear(1-extent, bounds.getMinimum().x(), 1e-12);
        expectNear(1+extent, bounds.getMaximum().x(), 1e-12);
        expectNear(-2-extent, bounds.getMinimum().y(), 1e-12);
        expectNear(-2+extent, bounds.getMaximum().y(), 1e-12);
        expectNear(-1, bounds.getMinimum().z(), 1e-12);
        expectNear(2, bounds.getMaximum().z(), 1e-12);
        expectDoubleEq(bounds.getMinimum().x(), legacy[0]);
        expectDoubleEq(bounds.getMaximum().z(), legacy[5]);

        // Action
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(quadric);
        body.setPosition(new Vector3Dd(4,0,0));
        body.setScale(new Vector3Dd(-2,1,1));
        body.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectNear(2-2*extent, bounds.getMinimum().x(), 1e-11);
        expectNear(2+2*extent, bounds.getMaximum().x(), 1e-11);
    }

    @Test
    void BoundsAreConservativeForUnboundedAndInvalidInputs()
    {
        // 1. Arrange
        GeometryBounds bounds = new GeometryBounds();
        QuadricSurface inverse = new QuadricSurface(new Vector3Dd(-1,-1,-1),new Vector3Dd(),new Vector3Dd(),1);

        // Action
        inverse.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        QuadricSurface cylinder = new QuadricSurface(new Vector3Dd(1,1,0),new Vector3Dd(),new Vector3Dd(),-1);
        cylinder.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        QuadricSurface tiny = new QuadricSurface(new Vector3Dd(1e-15,1,1),new Vector3Dd(),new Vector3Dd(),-1);
        tiny.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        QuadricSurface invalid = new QuadricSurface(new Vector3Dd(Double.POSITIVE_INFINITY,1,1),new Vector3Dd(),new Vector3Dd(),-1);
        invalid.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, bounds.getKind());

        // Action
        QuadricSurface overflow = new QuadricSurface(new Vector3Dd(1e200,1e200,1e200),new Vector3Dd(),new Vector3Dd(),-1);
        overflow.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, bounds.getKind());
    }

    @Test
    void MixedTermSolidIntervalsAgreeWithAnalyticRoots()
    {
        // 1. Arrange
        QuadricSurface quadric = new QuadricSurface(new Vector3Dd(2,2,4),new Vector3Dd(2,0,0),new Vector3Dd(0,6,-4),-2);
        final Ray ray=Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        final RaySolidQueryStatus status = quadric.classifyRay(ray,new RayCrossingQuery(0,10),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        expectDoubleEq(4, result.getBoundaries().get(1).getT());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
    }
}
