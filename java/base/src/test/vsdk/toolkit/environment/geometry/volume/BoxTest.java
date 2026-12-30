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
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/BoxTest.cpp`;
each test method has the name of its cpp test.
*/
class BoxTest
{
    @Test
    void InstancePreservesAffineParameterAndProvenance()
    {
        // 1. Arrange
        Box box = new Box(2,2,2);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(box);
        body.setPosition(new Vector3Dd(10,0,0));
        body.setScale(new Vector3Dd(-2,3,1));
        final Ray ray = Ray.fromAffine(new Vector3Dd(4,0,0), new Vector3Dd(2,0,0));
        GeometryQueryWorkspace workspace = new GeometryQueryWorkspace();

        // Action
        final RaySolidQueryStatus status =
            body.classifyRay(ray, new RayCrossingQuery(0,5), workspace.solidResult());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);

        // Action
        RayInstanceStep step = new RayInstanceStep();
        final boolean instanceFound =
            workspace.solidResult().getBoundaries().get(0).getInstance(0, step);
        final GeometryContainment firstContainment = body.classifyPoint(new Vector3Dd(10,0,0), 0.1);
        final GeometryContainment secondContainment = body.classifyPoint(new Vector3Dd(12.05,0,0), 0.1);
        final GeometryContainment thirdContainment = body.classifyPoint(new Vector3Dd(10,2.95,0), 0.1);
        final GeometryContainment fourthContainment = body.classifyPoint(new Vector3Dd(7.8,0,0), 0.1);

        // Assert
        expectEq(2, workspace.solidResult().getBoundaries().size());
        expectDoubleEq(2, workspace.solidResult().getBoundaries().get(0).getT());
        expectDoubleEq(4, workspace.solidResult().getBoundaries().get(1).getT());
        expectEq(box, workspace.solidResult().getBoundaries().get(0).getGeometry());
        expectTrue(instanceFound);
        expectEq(body, step.getInstance());
        // Certified under the reflected nonuniform placement: world x in [8,12],
        // y in [-3,3], z in [-1,1].
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
    }

    @Test
    void ArbitraryBoundsSupportSharedSolidQueriesAndDeferredDetail()
    {
        // 1. Arrange
        Box box = new Box(new Vector3Dd(-2,-1,-3),new Vector3Dd(4,3,1));
        final Ray ray=Ray.fromAffine(new Vector3Dd(-4,0,0),new Vector3Dd(1,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        final RayFirstHitStatus firstHitStatus =
            box.queryFirstHit(ray,new RayCrossingQuery(0,10),hit,boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectDoubleEq(2, boundary.getT());
        expectEq(box, boundary.getGeometry());
        expectDoubleEq(-2, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());

        // Action
        boundary.setNormalReversed(true);
        RayHit deferred = new RayHit(RayHit.DETAIL_NORMAL,false);
        final RayFirstHitStatus secondHitStatus = box.querySurfaceDetail(ray,boundary,deferred);

        // Assert
        expectEq(RayFirstHitStatus.Hit, secondHitStatus);
        expectDoubleEq(1, deferred.getNormal().x());

        // Action
        RaySolidClassification result = new RaySolidClassification();
        final RaySolidQueryStatus status = box.classifyRay(ray,new RayCrossingQuery(0,10),result);
        final GeometryContainment containment = box.classifyPoint(new Vector3Dd(0,0,0),0);
        final boolean hitFound = box.doIntersectionFirstHit(ray,hit);
        Geometry clone=box.copyGeometry();

        // Assert
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        expectDoubleEq(8, result.getBoundaries().get(1).getT());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
        expectEq(GeometryContainment.Inside, containment);
        expectTrue(hitFound);
        expectDoubleEq(-2, hit.getPoint().x());
        expectNe(null, clone);

        // Action
        GeometryBounds copied = new GeometryBounds();
        clone.getBounds(copied);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, copied.getKind());
        expectDoubleEq(-2, copied.getMinimum().x());
        expectDoubleEq(4, copied.getMaximum().x());

        // Action
        box.getRawBounds()[0]=new Vector3Dd(-1,-1,-3);
        final RayFirstHitStatus thirdHitStatus =
            box.queryFirstHit(ray,new RayCrossingQuery(0,10),null,boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, thirdHitStatus);
        expectDoubleEq(3, boundary.getT());
    }

    @Test
    void FirstHitCrossingsAndClippedSolidShareAffineParameters()
    {
        // 1. Arrange
        Box box = new Box(2,2,2);
        final Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayCrossingTestCollector hits = new RayCrossingTestCollector();
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        RayBoundary boundary = new RayBoundary();

        // Action
        final RayCrossingSupport crossingSupport =
            box.emitRayCrossings(ray, new RayCrossingQuery(0,4), hits);
        final RayFirstHitStatus firstHitStatus =
            box.queryFirstHit(ray, new RayCrossingQuery(0,4), hit, boundary);

        // Assert
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(hits.roots).hasSize(2);
        expectDoubleEq(1, hits.roots.get(0));
        expectDoubleEq(2, hits.roots.get(1));
        assertThat(hits.kinds.get(0)).isEqualTo(RayCrossingKind.Entering);
        assertThat(hits.kinds.get(1)).isEqualTo(RayCrossingKind.Leaving);
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(1, hit.getHitDistance());
        expectDoubleEq(-1, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());
        assertThat(boundary.getGeometry()).isSameAs(box);
        assertThat(hit.isDetailAvailabilityKnown()).isTrue();
        assertThat(hit.getAvailableDetailMask()).isEqualTo(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        final RayFirstHitStatus secondHitStatus =
            box.queryFirstHit(ray, new RayCrossingQuery(1.1,1.9), hit);
        RaySolidClassification solid = new RaySolidClassification();
        final RaySolidQueryStatus firstStatus =
            box.classifyRay(ray, new RayCrossingQuery(1.1,1.9), solid);

        // Assert
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(firstStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(1);
        assertThat(solid.getInsideSegments().get(0)).isTrue();
        assertThat(solid.getBoundaries()).isEmpty();

        // Action
        final RaySolidQueryStatus secondStatus = box.classifyRay(ray, new RayCrossingQuery(1,2), solid);

        // Assert
        assertThat(secondStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getBoundaries()).hasSize(2);
        assertThat(solid.getInsideSegments()).hasSize(3);
        assertThat(solid.getInsideSegments().get(0)).isFalse();
        assertThat(solid.getInsideSegments().get(1)).isTrue();
        assertThat(solid.getInsideSegments().get(2)).isFalse();
    }

    @Test
    void TangencyOverlapAndNumericalFailuresAreExplicit()
    {
        // 1. Arrange
        Box box = new Box(2,2,2);
        RayCrossingTestCollector tangent = new RayCrossingTestCollector();
        final Ray corner = Ray.fromAffine(new Vector3Dd(-2,0,0), new Vector3Dd(1,1,0));
        RaySolidClassification solid = new RaySolidClassification();
        RayCrossingTestCollector overlap = new RayCrossingTestCollector();

        // Action
        final RayCrossingSupport tangentCrossingSupport =
            box.emitRayCrossings(corner, new RayCrossingQuery(0,4), tangent);
        final RaySolidQueryStatus cornerStatus =
            box.classifyRay(corner, new RayCrossingQuery(0,4), solid);
        final Ray alongFace = Ray.fromAffine(new Vector3Dd(-2,1,0), new Vector3Dd(1,0,0));
        final RayCrossingSupport overlapCrossingSupport =
            box.emitRayCrossings(alongFace, new RayCrossingQuery(0,4), overlap);

        // Assert
        assertThat(tangentCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(tangent.roots).hasSize(1);
        expectDoubleEq(1, tangent.roots.get(0));
        assertThat(tangent.kinds.get(0)).isEqualTo(RayCrossingKind.Tangent);
        assertThat(cornerStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(solid.getInsideSegments()).hasSize(1);
        assertThat(solid.getInsideSegments().get(0)).isFalse();
        assertThat(overlapCrossingSupport).isEqualTo(RayCrossingSupport.Indeterminate);

        // Action
        final RaySolidQueryStatus alongFaceStatus =
            box.classifyRay(alongFace, new RayCrossingQuery(0,4), solid);
        final RayFirstHitStatus firstHitStatus = box.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd()), new RayCrossingQuery(0,4), null);
        final RayFirstHitStatus secondHitStatus = box.queryFirstHit(
            corner, new RayCrossingQuery(0,4,0.001), null);
        final RayFirstHitStatus thirdHitStatus = box.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(-1e300,0,0), new Vector3Dd(1,0,0)),
            new RayCrossingQuery(0,Double.POSITIVE_INFINITY), null);

        // Assert
        assertThat(alongFaceStatus).isEqualTo(RaySolidQueryStatus.Indeterminate);
        assertThat(solid.getInsideSegments()).isEmpty();
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.InvalidInput);
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Indeterminate);

        // Action
        RayCrossingTestCollector parallelMiss = new RayCrossingTestCollector();
        final RayCrossingSupport parallelMissCrossingSupport = box.emitRayCrossings(
            Ray.fromAffine(new Vector3Dd(0,2,0), new Vector3Dd(1,0,0)),
            new RayCrossingQuery(0,4), parallelMiss);

        // Assert
        assertThat(parallelMissCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(parallelMiss.roots).isEmpty();

        // Action
        Box invalid = new Box(2,-2,2);
        final RayFirstHitStatus fourthHitStatus =
            invalid.queryFirstHit(corner, new RayCrossingQuery(0,4), null);

        // Assert
        assertThat(fourthHitStatus).isEqualTo(RayFirstHitStatus.InvalidInput);
    }

    @Test
    void EuclideanContainmentBoundsAndIndependentCopy()
    {
        // 1. Arrange
        Box box = new Box(2,4,6);
        GeometryBounds bounds = new GeometryBounds();

        // Action
        final GeometryContainment firstContainment = box.classifyPoint(new Vector3Dd(0,0,0), 0);
        final GeometryContainment secondContainment = box.classifyPoint(new Vector3Dd(1,0,0), 0);
        final GeometryContainment thirdContainment = box.classifyPoint(new Vector3Dd(1.05,2.05,0), 0.1);
        final GeometryContainment fourthContainment =
            box.classifyPoint(new Vector3Dd(1.08,2.08,0), 0.1);
        final GeometryContainment fifthContainment = box.classifyPoint(new Vector3Dd(), -1);
        box.getBounds(bounds);

        // Assert
        assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(secondContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(thirdContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(fourthContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(fifthContainment).isEqualTo(GeometryContainment.InvalidInput);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        expectDoubleEq(-1, bounds.getMinimum().x());
        expectDoubleEq(3, bounds.getMaximum().z());

        // Action
        Geometry copy = box.copyGeometry();

        // Assert
        assertThat(copy).isNotNull();

        // Action
        box.setSize(4,4,4);
        final GeometryContainment sixthContainment = copy.classifyPoint(new Vector3Dd(1.5,0,0), 0);

        // Assert
        assertThat(sixthContainment).isEqualTo(GeometryContainment.Outside);
    }

    @Test
    void ArbitraryBoundsAndParallelPolicy()
    {
        // 1. Arrange
        final Vector3Dd minimum = new Vector3Dd(-2,-1,-3), maximum = new Vector3Dd(4,3,1);
        double[] entry = {Double.NEGATIVE_INFINITY}, exit = {Double.POSITIVE_INFINITY};
        boolean[] overlap = {false};

        // Action
        final RayFirstHitStatus firstHitStatus =
            Box.intersectBounds(new Vector3Dd(-4,0,0), new Vector3Dd(1,0,0),
            minimum, maximum, 0, true, entry, exit, overlap);

        // Assert
        assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectDoubleEq(2, entry[0]);
        expectDoubleEq(8, exit[0]);
        assertThat(overlap[0]).isFalse();

        // Action
        entry[0] = 0;
        exit[0] = Double.POSITIVE_INFINITY;
        final RayFirstHitStatus secondHitStatus = Box.intersectBounds(new Vector3Dd(5,0,0),
            new Vector3Dd(-1e-8,1,0), minimum, maximum, 1e-7, false, entry, exit, overlap);
        entry[0] = Double.NEGATIVE_INFINITY;
        exit[0] = Double.POSITIVE_INFINITY;
        final RayFirstHitStatus thirdHitStatus =
            Box.intersectBounds(new Vector3Dd(-4,3,0), new Vector3Dd(1,0,0),
            minimum, maximum, 0, true, entry, exit, overlap);

        // Assert
        assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        assertThat(thirdHitStatus).isEqualTo(RayFirstHitStatus.Hit);
        assertThat(overlap[0]).isTrue();
    }

    @Test
    void given_aRayThatStartsOnAFace_when_itEnters_then_itHitsTheOppositeFace()
    {
        // 1. Arrange
        Box box = new Box(2, 2, 2);
        double[] roundings = {-5e-7, -1e-12, 0, 1e-12, 5e-7};

        for ( int axis = 0; axis < 3; axis++ ) {
            for ( int side = -1; side <= 1; side += 2 ) {
                for ( double rounding : roundings ) {
                    Vector3Dd inside = new Vector3Dd(
                        axis == 0 ? -side : 0, axis == 1 ? -side : 0, axis == 2 ? -side : 0);
                    Ray ray = new Ray(inside.multiply(-1 + rounding), inside);
                    RayHit hit = new RayHit();

                    // Action
                    boolean found = box.doIntersectionFirstHit(ray, hit);

                    // Assert
                    assertThat(found).isTrue();
                    assertThat(Math.abs(hit.getRay().getT() - 2)).isLessThan(1e-6);
                    assertThat(hit.getNormal().subtract(inside).length()).isLessThan(1e-12);
                }
            }
        }
    }
}
