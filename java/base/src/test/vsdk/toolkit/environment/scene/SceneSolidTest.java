package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.GeometryDistanceStatus;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class SceneSolidTest
{
    private static final Vector3Dd ORIGIN = new Vector3Dd(0, 0, 0);
    private static final Ray RAY = Ray.fromAffine(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -1));

    /** The box [8, 12] x [-1, 1] x [-1, 1]. */
    private static SimpleBody placedBox()
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Box(2, 2, 2));
        body.setScale(new Vector3Dd(2, 1, 1));
        body.setPosition(new Vector3Dd(10, 0, 0));
        return body;
    }

    private static GeometryBounds box(double x, double half)
    {
        GeometryBounds bounds = new GeometryBounds();
        assertThat(bounds.setFinite(new Vector3Dd(x - half, -half, -half),
            new Vector3Dd(x + half, half, half))).isTrue();
        return bounds;
    }

    /** Bodies whose placement is Invalid and Indeterminate. */
    private static SimpleBody[] wronglyPlaced()
    {
        SimpleBody flat = new SimpleBody();
        flat.setGeometry(new Sphere(1));
        flat.setScale(new Vector3Dd(0, 1, 1));
        SimpleBody almostFlat = new SimpleBody();
        almostFlat.setGeometry(new Sphere(1));
        almostFlat.setScale(new Vector3Dd(1e-20, 1, 1));
        return new SimpleBody[] { flat, almostFlat };
    }

    @Test
    void given_aName_when_set_then_isReturnedAndChangesTheVersion()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        String initial = body.getName();
        long before = body.getModificationVersion();

        // Action
        body.setName("lamp");

        // Assert
        assertThat(initial).isEmpty();
        assertThat(body.getName()).isEqualTo("lamp");
        assertThat(body.getModificationVersion()).isEqualTo(before + 1);
    }

    @Test
    void given_aPlacedSolid_when_aWorldBoxIsClassified_then_onlyCertainAnswersAreGiven()
    {
        // 1. Arrange
        SimpleBody body = placedBox();

        // Action
        GeometryContainment inside = body.classifyWorldBoxCertified(box(11, 0.5));
        GeometryContainment outside = body.classifyWorldBoxCertified(box(0, 0.5));
        GeometryContainment crossing = body.classifyWorldBoxCertified(box(12, 0.5));

        // Assert
        assertThat(inside).isEqualTo(GeometryContainment.Inside);
        assertThat(outside).isEqualTo(GeometryContainment.Outside);
        assertThat(crossing).isEqualTo(GeometryContainment.Indeterminate);
    }

    @Test
    void given_anInvertedSolid_when_aBoxOrPointIsClassified_then_theSidesAreExchanged()
    {
        // 1. Arrange
        SimpleBody body = placedBox();
        Matrix4x4d forward = body.getAffinePlacement();
        Matrix4x4d inverse = forward.inverse();

        // Action
        GeometryContainment boxInHole = SceneSolid.classifyPlacedBoxCertified(
            body.getGeometry(), true, inverse, box(11, 0.5));
        GeometryContainment boxAway = SceneSolid.classifyPlacedBoxCertified(
            body.getGeometry(), true, inverse, box(0, 0.5));
        GeometryContainment pointInHole = SceneSolid.classifyPlacedPointCertified(
            body.getGeometry(), true, forward, inverse, new Vector3Dd(11, 0, 0), 0.1);
        GeometryContainment pointAway = SceneSolid.classifyPlacedPointCertified(
            body.getGeometry(), true, forward, inverse, ORIGIN, 0.1);
        GeometryContainment pointOnTheSide = SceneSolid.classifyPlacedPointCertified(
            body.getGeometry(), true, forward, inverse, new Vector3Dd(12, 0, 0), 0.1);

        // Assert
        assertThat(boxInHole).isEqualTo(GeometryContainment.Outside);
        assertThat(boxAway).isEqualTo(GeometryContainment.Inside);
        assertThat(pointInHole).isEqualTo(GeometryContainment.Outside);
        assertThat(pointAway).isEqualTo(GeometryContainment.Inside);
        assertThat(pointOnTheSide).isEqualTo(GeometryContainment.Boundary);
    }

    @Test
    void given_boxesThatAreNotFinite_when_classified_then_thereIsNoAnswer()
    {
        // 1. Arrange
        SimpleBody body = placedBox();
        GeometryBounds unsupported = new GeometryBounds();
        GeometryBounds empty = new GeometryBounds();
        empty.setEmpty();
        GeometryBounds unbounded = new GeometryBounds();
        unbounded.setUnbounded();

        // Action
        GeometryContainment fromUnsupported = body.classifyWorldBoxCertified(unsupported);
        GeometryContainment fromEmpty = body.classifyWorldBoxCertified(empty);
        GeometryContainment fromUnbounded = body.classifyWorldBoxCertified(unbounded);

        // Assert
        assertThat(fromUnsupported).isEqualTo(GeometryContainment.Unsupported);
        assertThat(fromEmpty).isEqualTo(GeometryContainment.Indeterminate);
        assertThat(fromUnbounded).isEqualTo(GeometryContainment.Indeterminate);
    }

    @Test
    void given_aBodyWithoutGeometry_when_queried_then_nothingIsSupported()
    {
        // 1. Arrange
        SimpleBody empty = new SimpleBody();
        GeometryBounds bounds = new GeometryBounds();
        GeometryBounds solidBounds = new GeometryBounds();
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action
        empty.getWorldBounds(bounds);
        empty.getSolidWorldBounds(solidBounds);
        GeometryContainment point = empty.classifyPoint(ORIGIN, 0);
        GeometryContainment certified = empty.classifyPointCertified(ORIGIN, 0);
        GeometryContainment box = empty.classifyWorldBoxCertified(box(0, 1));
        RayCrossingSupport support =
            empty.emitRayCrossings(RAY, new RayCrossingQuery(0, 20), crossings);
        RaySolidQueryStatus status = empty.classifyRay(RAY, new RayCrossingQuery(0, 20),
            new RaySolidClassification());

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Empty);
        assertThat(solidBounds.getKind()).isEqualTo(GeometryBounds.Kind.Unsupported);
        assertThat(point).isEqualTo(GeometryContainment.Unsupported);
        assertThat(certified).isEqualTo(GeometryContainment.Unsupported);
        assertThat(box).isEqualTo(GeometryContainment.Unsupported);
        assertThat(support).isEqualTo(RayCrossingSupport.Unsupported);
        assertThat(status).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(empty.getSolidEquivalenceGeometry()).isNull();
    }

    @Test
    void given_wrongPlacements_when_queried_then_everyQueryReportsThem()
    {
        // 1. Arrange
        SimpleBody[] bodies = wronglyPlaced();
        GeometryContainment[] containment = {
            GeometryContainment.InvalidInput, GeometryContainment.Indeterminate };
        GeometryDistanceStatus[] distance = {
            GeometryDistanceStatus.InvalidInput, GeometryDistanceStatus.Indeterminate };
        RayCrossingSupport[] support = {
            RayCrossingSupport.InvalidInput, RayCrossingSupport.Indeterminate };
        RaySolidQueryStatus[] status = {
            RaySolidQueryStatus.InvalidInput, RaySolidQueryStatus.Indeterminate };

        for ( int i = 0; i < bodies.length; i++ ) {
            double[] lower = { -5 };
            double[] upper = { -6 };
            GeometryContainment[] side = { null };

            // Action
            GeometryContainment point = bodies[i].classifyPoint(ORIGIN, 0);
            GeometryContainment certified = bodies[i].classifyPoint(ORIGIN, 0.1);
            GeometryContainment box = bodies[i].classifyWorldBoxCertified(box(0, 1));
            GeometryDistanceStatus estimated =
                bodies[i].estimateBoundaryDistance(ORIGIN, lower, upper);
            GeometryDistanceStatus enclosed = bodies[i].encloseBoundaryDistance(ORIGIN,
                new Vector3Dd(1, 0, 0), side, lower, upper);
            GeometryDistanceStatus minimum =
                bodies[i].encloseMinimumBoundaryDistance(ORIGIN, 0.1, side, lower, upper);
            RayCrossingSupport crossings = bodies[i].emitRayCrossings(RAY,
                new RayCrossingQuery(0, 20), new RayCrossingTestCollector());
            RaySolidQueryStatus ray = bodies[i].classifyRay(RAY,
                new RayCrossingQuery(0, 20), new RaySolidClassification());

            // Assert
            assertThat(point).isEqualTo(containment[i]);
            assertThat(certified).isEqualTo(containment[i]);
            assertThat(box).isEqualTo(containment[i]);
            assertThat(estimated).isEqualTo(distance[i]);
            assertThat(enclosed).isEqualTo(distance[i]);
            assertThat(minimum).isEqualTo(distance[i]);
            assertThat(crossings).isEqualTo(support[i]);
            assertThat(ray).isEqualTo(status[i]);
            // The outputs are unchanged on failure
            assertThat(lower[0]).isEqualTo(-5);
            assertThat(upper[0]).isEqualTo(-6);
            assertThat(side[0]).isNull();
        }
    }

    @Test
    void given_inputsThatAreNotFinite_when_classified_then_areInvalid()
    {
        // 1. Arrange
        SimpleBody body = placedBox();
        Vector3Dd[] points = { new Vector3Dd(Double.NaN, 0, 0),
            new Vector3Dd(0, Double.POSITIVE_INFINITY, 0), new Vector3Dd(0, 0, Double.NaN) };
        double[] tolerances = { -1, Double.NaN, Double.POSITIVE_INFINITY };

        for ( Vector3Dd point : points ) {
            // Action
            GeometryContainment classified = body.classifyPoint(point, 0);
            GeometryContainment certified = body.classifyPointCertified(point, 0);
            GeometryDistanceStatus distance =
                body.estimateBoundaryDistance(point, new double[1], new double[1]);
            RaySolidQueryStatus fromOrigin = body.classifyRay(
                Ray.fromAffine(point, new Vector3Dd(0, 0, 1)), new RayCrossingQuery(0, 20),
                new RaySolidClassification());
            RaySolidQueryStatus towards = body.classifyRay(Ray.fromAffine(ORIGIN, point),
                new RayCrossingQuery(0, 20), new RaySolidClassification());

            // Assert
            assertThat(classified).isEqualTo(GeometryContainment.InvalidInput);
            assertThat(certified).isEqualTo(GeometryContainment.InvalidInput);
            assertThat(distance).isEqualTo(GeometryDistanceStatus.InvalidInput);
            assertThat(fromOrigin).isEqualTo(RaySolidQueryStatus.InvalidInput);
            assertThat(towards).isEqualTo(RaySolidQueryStatus.InvalidInput);
        }
        for ( double tolerance : tolerances ) {
            // Action
            GeometryContainment classified = body.classifyPoint(ORIGIN, tolerance);
            GeometryContainment certified = body.classifyPointCertified(ORIGIN, tolerance);

            // Assert
            assertThat(classified).isEqualTo(GeometryContainment.InvalidInput);
            assertThat(certified).isEqualTo(GeometryContainment.InvalidInput);
        }
    }

    @Test
    void given_aSurface_when_queriedAsASolid_then_hasBoundsButNoInterior()
    {
        // 1. Arrange
        SimpleBody plane = new SimpleBody();
        plane.setGeometryReference(new InfinitePlane(0, 0, 1, 0));
        GeometryBounds solidBounds = new GeometryBounds();

        // Action
        plane.getSolidWorldBounds(solidBounds);
        GeometryDistanceStatus distance =
            plane.estimateBoundaryDistance(ORIGIN, new double[1], new double[1]);

        // Assert
        assertThat(solidBounds.getKind()).isEqualTo(GeometryBounds.Kind.Unsupported);
        // Only the distance to placed spheres is available
        assertThat(distance).isEqualTo(GeometryDistanceStatus.Unsupported);
    }

    @Test
    void given_aPlacedSphere_when_itsBoundaryDistanceIsEnclosed_then_containsTheExactOne()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Sphere(1));
        body.setScale(new Vector3Dd(2, 2, 2));
        body.setPosition(new Vector3Dd(1, 0, 0));
        GeometryContainment[] side = { null };
        double[] lower = { 0 };
        double[] upper = { 0 };
        double[] estimated = { 0 };

        // Action
        GeometryDistanceStatus status = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(6, 0, 0), 1e-3, side, lower, upper);
        GeometryDistanceStatus estimatedStatus = body.estimateBoundaryDistance(
            new Vector3Dd(6, 0, 0), estimated, new double[1]);

        // Assert
        assertThat(status).isEqualTo(GeometryDistanceStatus.Valid);
        assertThat(side[0]).isEqualTo(GeometryContainment.Outside);
        assertThat(lower[0]).isLessThanOrEqualTo(3);
        assertThat(upper[0]).isGreaterThanOrEqualTo(3);
        assertThat(upper[0] - lower[0]).isLessThanOrEqualTo(1e-3);
        assertThat(estimatedStatus).isEqualTo(GeometryDistanceStatus.Valid);
        assertThat(estimated[0]).isCloseTo(3, within(1e-9));
    }
}
