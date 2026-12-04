// Checks the exact predicates and the constructions in cases that the example polygons do not reach.

#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

static double above(double value)
{
    return Math::nextAfter(value, 1e300);
}

static double below(double value)
{
    return Math::nextAfter(value, -1e300);
}

TEST(PlanarGeometryTests, orientation)
{
    const Vector2Dd q(12.0, 12.0);
    const Vector2Dd r(24.0, 24.0);
    // orientation: collinear
    EXPECT_EQ(0, _PlanarPredicates::orientation(Vector2Dd(0.5, 0.5), q, r));
    // orientation: right by 1 ulp
    EXPECT_EQ(-1, _PlanarPredicates::orientation(Vector2Dd(above(0.5), 0.5), q, r));
    // orientation: left by 1 ulp
    EXPECT_EQ(1, _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), q, r));
    // orientation: exchanged points
    EXPECT_EQ(-1, _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), r, q));
    // orientation: underflow
    EXPECT_EQ(1, _PlanarPredicates::orientation(Vector2Dd(0.0, 0.0), Vector2Dd(1e-200, 0.0),
        Vector2Dd(0.0, 1e-200)));
}

TEST(PlanarGeometryTests, circle)
{
    const Vector2Dd p(1.0, 0.0);
    const Vector2Dd q(0.0, 1.0);
    const Vector2Dd r(-1.0, 0.0);
    // circle: cocircular
    EXPECT_EQ(0, _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, -1.0)));
    // circle: inside by 1 ulp
    EXPECT_EQ(1, _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, above(-1.0))));
    // circle: outside by 1 ulp
    EXPECT_EQ(-1, _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, below(-1.0))));
    // circle: clockwise
    EXPECT_EQ(-1, _PlanarPredicates::sideOfOrientedCircle(r, q, p, Vector2Dd(0.0, 0.0)));
}

TEST(PlanarGeometryTests, otherPredicates)
{
    const Vector2Dd origin(0.0, 0.0);
    const Vector2Dd right(1.0, 0.0);
    // angle: right
    EXPECT_EQ(0, _PlanarPredicates::angle(right, origin, Vector2Dd(0.0, 1.0)));
    // angle: acute
    EXPECT_EQ(1, _PlanarPredicates::angle(right, origin, Vector2Dd(1e-300, 1.0)));
    // angle: obtuse
    EXPECT_EQ(-1, _PlanarPredicates::angle(right, origin, Vector2Dd(-1e-300, 1.0)));

    // distance: equal
    EXPECT_EQ(0, _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(5.0, 0.0)));
    // distance: closer by 1 ulp
    EXPECT_EQ(-1, _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(above(5.0), 0.0)));

    const _PlanarTriangle triangle(origin, Vector2Dd(2.0, 0.0), Vector2Dd(0.0, 2.0));
    // circumcenter: on the line
    EXPECT_EQ(0, _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(3.0, 3.0)), triangle));
    // circumcenter: to the right
    EXPECT_EQ(-1, _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(0.0, 1.0)), triangle));
    // circumcenter: to the left
    EXPECT_EQ(1, _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(Vector2Dd(0.0, 1.0), origin), triangle));
}

static void checkCrossing(const _PlanarSegment& segment, const _PlanarSegment& other, const Vector2Dd& expected,
    const char* message)
{
    const long previousFailures = VitralTestCase::failures();
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(segment, other) == expected);
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(other, segment) == expected);
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(
        _PlanarSegment(segment.target, segment.source), other) == expected);
    if (VitralTestCase::failures() != previousFailures) {
        printf("  in %s\n", message);
    }
}

TEST(PlanarGeometryTests, crossing)
{
    // CGAL 6.3-beta1 gives (7, 0) for this one.
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(4.0, 0.0)),
        _PlanarSegment(Vector2Dd(1.0, -1.0), Vector2Dd(1.0, 3.0)), Vector2Dd(1.0, 0.0), "crossing: exact");
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(1.0, 1.0)),
        _PlanarSegment(Vector2Dd(0.0, 1.0), Vector2Dd(1.0, -1.0)), Vector2Dd(1.0 / 3.0, 1.0 / 3.0),
        "crossing: rounded 1/3");
    checkCrossing(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(10.0, 10.0)),
        _PlanarSegment(Vector2Dd(0.0, 22.0), Vector2Dd(4.0, -2.0)), Vector2Dd(22.0 / 7.0, 22.0 / 7.0),
        "crossing: rounded 22/7");

    Vector2Dd point(5.0, 5.0);
    // intersection: parallel segments
    EXPECT_TRUE(!_PlanarConstructions::intersect(_PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(1.0, 0.0)),
        _PlanarSegment(Vector2Dd(0.0, 1.0), Vector2Dd(1.0, 1.0)), point) && point == Vector2Dd(5.0, 5.0));
}

VITRAL_TEST_MAIN()
