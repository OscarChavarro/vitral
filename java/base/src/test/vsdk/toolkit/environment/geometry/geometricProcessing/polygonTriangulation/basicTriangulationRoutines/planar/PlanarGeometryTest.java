package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.GTestAssertions.expectNear;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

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
            new _PlanarSegment(segment.getTarget(), segment.getSource()), other), expected), message);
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

    /** The answer can not depend on the order nor on the direction of the segments. */
    @Test
    void given_segments_when_intersected_then_onlyASinglePointIsGiven()
    {
        // 1. Arrange
        // The two segments, and then the point: crossings, and ends on the other segment
        double[][] hits = {{0, 0, 4, 0, 0, 0, 1, 5, 0, 0}, {0, 0, 4, 0, 1, 5, 4, 0, 4, 0}, {0, 0, 4, 0, 4, 0, 5, 5, 4, 0},
            {0, 0, 4, 0, 1, 0, 6, 3, 1, 0}, {0, 0, 4, 0, 2, 2, 6, -2, 4, 0}, {0, 0, 4, 0, 1, 0, 2, 3, 1, 0},
            {0, 0, 4, 0, 1, 3, 2, 0, 2, 0}, {1, 0, 1, 4, 0, 2, 3, 2, 1, 2}, {0, 0, 4, 4, 0, 4, 4, 0, 2, 2},
            {0, 0, 4, 4, 2, 0, 5, 6, 4, 4}, {0, 0, 4, 2, 1, 2, 3, 0, 2, 1}};
        // Overlapped, equal, parallel and separated segments
        double[][] misses = {{0, 0, 4, 0, 1, 0, 6, 0}, {0, 0, 4, 0, 1, 0, 3, 0}, {0, 0, 4, 0, 0, 0, 4, 0}, {0, 0, 4, 0, 0, 0, 6, 0},
            {0, 0, 4, 0, 2, 0, 4, 0}, {0, 0, 1, 1, 2, 0, 3, 5}, {0, 0, 2, 2, 1, 2, 3, 3}, {0, 0, 4, 0, 1, 1, 2, 3}};

        for ( int k = 0; k < 19; ++k ) {
            double[] v = k < 11 ? hits[k] : misses[k - 11];
            Vector2Dd[] p = {new Vector2Dd(v[0], v[1]), new Vector2Dd(v[2], v[3]),
                new Vector2Dd(v[4], v[5]), new Vector2Dd(v[6], v[7])};
            for ( int order = 0; order < 8; ++order ) {
                _PlanarSegment first = new _PlanarSegment(p[order & 1], p[1 - (order & 1)]);
                _PlanarSegment second = new _PlanarSegment(p[2 + (order >> 1 & 1)], p[3 - (order >> 1 & 1)]);
                Vector2Dd point = new Vector2Dd(-7, -8);

                // Action
                boolean found = order < 4 ? _PlanarConstructions.intersect(first, second, point) :
                    _PlanarConstructions.intersect(second, first, point);

                // Assert
                expectEq(k < 11, found, k + " " + order);
                expectNear(k < 11 ? v[8] : -7, point.x(), 1e-15, k + " " + order);
                expectNear(k < 11 ? v[9] : -8, point.y(), 1e-15, k + " " + order);
            }
        }
    }

    @Test
    void given_lines_when_intersected_then_theParallelAndTheFarOnesHaveNoPoint()
    {
        // 1. Arrange
        _PlanarLine line = new _PlanarLine(new Vector2Dd(0, 0), new Vector2Dd(4, 0));
        _PlanarLine crossing = new _PlanarLine(new Vector2Dd(1, 1), new Vector2Dd(3, -1));
        _PlanarLine parallel = new _PlanarLine(new Vector2Dd(0, 1), new Vector2Dd(4, 1));
        _PlanarLine almostParallel = new _PlanarLine(new Vector2Dd(0, 1e300), new Vector2Dd(1e-10, 1e300));
        Vector2Dd point = new Vector2Dd(-7, -8);
        Vector2Dd unchanged = new Vector2Dd(-7, -8);

        // Action
        boolean isFound = _PlanarConstructions.intersect(line, crossing, point);
        boolean isParallelFound = _PlanarConstructions.intersect(line, parallel, unchanged);
        boolean isFarFound = _PlanarConstructions.intersect(
            new _PlanarLine(new Vector2Dd(0, 0), new Vector2Dd(1e-10, 1e-300)), almostParallel, unchanged);

        // Assert
        expectTrue(isFound, "crossing");
        expectNear(2, point.x(), 1e-15, "x");
        expectNear(0, point.y(), 1e-15, "y");
        expectTrue(!isParallelFound, "parallel");
        expectTrue(!isFarFound, "far");
        expectTrue(_PlanarPredicates.areEqual(unchanged, new Vector2Dd(-7, -8)), "unchanged");
    }
}
