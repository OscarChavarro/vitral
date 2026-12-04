package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/**
Checks the exact predicates and the constructions in cases that the example polygons do not reach.
*/
class PlanarGeometryTest
{
    private static double above(double value)
    {
        return Math.nextAfter(value, 1e300);
    }

    private static double below(double value)
    {
        return Math.nextAfter(value, -1e300);
    }

    @Test
    void orientation()
    {
        // 1. Arrange
        Vector2Dd q = new Vector2Dd(12.0, 12.0);
        Vector2Dd r = new Vector2Dd(24.0, 24.0);

        // Action
        int firstOrientation = _PlanarPredicates.orientation(new Vector2Dd(0.5, 0.5), q, r);
        int secondOrientation = _PlanarPredicates.orientation(new Vector2Dd(above(0.5), 0.5), q, r);
        int thirdOrientation = _PlanarPredicates.orientation(new Vector2Dd(0.5, above(0.5)), q, r);
        int fourthOrientation = _PlanarPredicates.orientation(new Vector2Dd(0.5, above(0.5)), r, q);
        int fifthOrientation =
            _PlanarPredicates.orientation(new Vector2Dd(0.0, 0.0), new Vector2Dd(1e-200, 0.0),
            new Vector2Dd(0.0, 1e-200));

        // Assert
        expectEq(0, firstOrientation, "orientation: collinear");
        expectEq(-1, secondOrientation, "orientation: right by 1 ulp");
        expectEq(1, thirdOrientation, "orientation: left by 1 ulp");
        expectEq(-1, fourthOrientation, "orientation: exchanged points");
        expectEq(1, fifthOrientation, "orientation: underflow");
    }

    @Test
    void circle()
    {
        // 1. Arrange
        Vector2Dd p = new Vector2Dd(1.0, 0.0);
        Vector2Dd q = new Vector2Dd(0.0, 1.0);
        Vector2Dd r = new Vector2Dd(-1.0, 0.0);

        // Action
        int firstSideOfOrientedCircle =
            _PlanarPredicates.sideOfOrientedCircle(p, q, r, new Vector2Dd(0.0, -1.0));
        int secondSideOfOrientedCircle =
            _PlanarPredicates.sideOfOrientedCircle(p, q, r, new Vector2Dd(0.0, above(-1.0)));
        int thirdSideOfOrientedCircle =
            _PlanarPredicates.sideOfOrientedCircle(p, q, r, new Vector2Dd(0.0, below(-1.0)));
        int fourthSideOfOrientedCircle =
            _PlanarPredicates.sideOfOrientedCircle(r, q, p, new Vector2Dd(0.0, 0.0));

        // Assert
        expectEq(0, firstSideOfOrientedCircle, "circle: cocircular");
        expectEq(1, secondSideOfOrientedCircle, "circle: inside by 1 ulp");
        expectEq(-1, thirdSideOfOrientedCircle, "circle: outside by 1 ulp");
        expectEq(-1, fourthSideOfOrientedCircle, "circle: clockwise");
    }

    @Test
    void otherPredicates()
    {
        // 1. Arrange
        Vector2Dd origin = new Vector2Dd(0.0, 0.0);
        Vector2Dd right = new Vector2Dd(1.0, 0.0);

        // Action
        int firstAngle = _PlanarPredicates.angle(right, origin, new Vector2Dd(0.0, 1.0));
        int secondAngle = _PlanarPredicates.angle(right, origin, new Vector2Dd(1e-300, 1.0));
        int thirdAngle = _PlanarPredicates.angle(right, origin, new Vector2Dd(-1e-300, 1.0));
        int firstCompareDistance =
            _PlanarPredicates.compareDistance(origin, new Vector2Dd(3.0, 4.0), new Vector2Dd(5.0, 0.0));
        int secondCompareDistance =
            _PlanarPredicates.compareDistance(origin, new Vector2Dd(3.0, 4.0), new Vector2Dd(above(5.0), 0.0));

        // Assert
        expectEq(0, firstAngle, "angle: right");
        expectEq(1, secondAngle, "angle: acute");
        expectEq(-1, thirdAngle, "angle: obtuse");
        expectEq(0, firstCompareDistance, "distance: equal");
        expectEq(-1, secondCompareDistance, "distance: closer by 1 ulp");

        // Action
        _PlanarTriangle triangle = new _PlanarTriangle(origin, new Vector2Dd(2.0, 0.0), new Vector2Dd(0.0, 2.0));
        int firstSideOfCircumcenter =
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(origin, new Vector2Dd(3.0, 3.0)), triangle);
        int secondSideOfCircumcenter =
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(origin, new Vector2Dd(0.0, 1.0)), triangle);
        int thirdSideOfCircumcenter =
            _PlanarPredicates.sideOfCircumcenter(new _PlanarSegment(new Vector2Dd(0.0, 1.0), origin), triangle);

        // Assert
        expectEq(0, firstSideOfCircumcenter, "circumcenter: on the line");
        expectEq(-1, secondSideOfCircumcenter, "circumcenter: to the right");
        expectEq(1, thirdSideOfCircumcenter, "circumcenter: to the left");
    }

    private static void checkCrossing(_PlanarSegment segment, _PlanarSegment other, Vector2Dd expected,
        String message)
    {
        expectTrue(_PlanarPredicates.areEqual(_PlanarConstructions.closestToCrossing(segment, other), expected), message);
        expectTrue(_PlanarPredicates.areEqual(_PlanarConstructions.closestToCrossing(other, segment), expected), message);
        expectTrue(_PlanarPredicates.areEqual(_PlanarConstructions.closestToCrossing(
            new _PlanarSegment(segment.target, segment.source), other), expected), message);
    }

    @Test
    void crossing()
    {
        // Action / Assert
        // CGAL 6.3-beta1 gives (7, 0) for this one.
        checkCrossing(new _PlanarSegment(new Vector2Dd(0.0, 0.0), new Vector2Dd(4.0, 0.0)),
            new _PlanarSegment(new Vector2Dd(1.0, -1.0), new Vector2Dd(1.0, 3.0)), new Vector2Dd(1.0, 0.0), "crossing: exact");
        checkCrossing(new _PlanarSegment(new Vector2Dd(0.0, 0.0), new Vector2Dd(1.0, 1.0)),
            new _PlanarSegment(new Vector2Dd(0.0, 1.0), new Vector2Dd(1.0, -1.0)), new Vector2Dd(1.0 / 3.0, 1.0 / 3.0),
            "crossing: rounded 1/3");
        checkCrossing(new _PlanarSegment(new Vector2Dd(0.0, 0.0), new Vector2Dd(10.0, 10.0)),
            new _PlanarSegment(new Vector2Dd(0.0, 22.0), new Vector2Dd(4.0, -2.0)), new Vector2Dd(22.0 / 7.0, 22.0 / 7.0),
            "crossing: rounded 22/7");

        // Action
        Vector2Dd point = new Vector2Dd(5.0, 5.0);
        boolean hitFound =
            !_PlanarConstructions.intersect(new _PlanarSegment(new Vector2Dd(0.0, 0.0), new Vector2Dd(1.0, 0.0)),
            new _PlanarSegment(new Vector2Dd(0.0, 1.0), new Vector2Dd(1.0, 1.0)), point) && _PlanarPredicates.areEqual(point, new Vector2Dd(5.0, 5.0));

        // Assert
        expectTrue(hitFound, "intersection: parallel segments");
    }
}
