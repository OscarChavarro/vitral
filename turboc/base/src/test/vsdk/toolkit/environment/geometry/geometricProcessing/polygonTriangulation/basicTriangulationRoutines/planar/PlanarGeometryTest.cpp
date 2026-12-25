// Checks the exact predicates and the constructions in cases that the example polygons do not reach.

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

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

TEST(PlanarGeometryTest, orientation)
{
    // 1. Arrange
    const Vector2Dd q(12.0, 12.0);
    const Vector2Dd r(24.0, 24.0);

    // Action
    const int collinear = _PlanarPredicates::orientation(Vector2Dd(0.5, 0.5), q, r);
    const int rightByOneUlp = _PlanarPredicates::orientation(Vector2Dd(above(0.5), 0.5), q, r);
    const int leftByOneUlp = _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), q, r);
    const int exchangedPoints = _PlanarPredicates::orientation(Vector2Dd(0.5, above(0.5)), r, q);
    const int underflow = _PlanarPredicates::orientation(Vector2Dd(0.0, 0.0), Vector2Dd(1e-200, 0.0),
        Vector2Dd(0.0, 1e-200));

    // Assert
    // orientation: collinear
    EXPECT_EQ(0, collinear);
    // orientation: right by 1 ulp
    EXPECT_EQ(-1, rightByOneUlp);
    // orientation: left by 1 ulp
    EXPECT_EQ(1, leftByOneUlp);
    // orientation: exchanged points
    EXPECT_EQ(-1, exchangedPoints);
    // orientation: underflow
    EXPECT_EQ(1, underflow);
}

TEST(PlanarGeometryTest, circle)
{
    // 1. Arrange
    const Vector2Dd p(1.0, 0.0);
    const Vector2Dd q(0.0, 1.0);
    const Vector2Dd r(-1.0, 0.0);

    // Action
    const int cocircular = _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, -1.0));
    const int insideByOneUlp = _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, above(-1.0)));
    const int outsideByOneUlp = _PlanarPredicates::sideOfOrientedCircle(p, q, r, Vector2Dd(0.0, below(-1.0)));
    const int clockwise = _PlanarPredicates::sideOfOrientedCircle(r, q, p, Vector2Dd(0.0, 0.0));

    // Assert
    // circle: cocircular
    EXPECT_EQ(0, cocircular);
    // circle: inside by 1 ulp
    EXPECT_EQ(1, insideByOneUlp);
    // circle: outside by 1 ulp
    EXPECT_EQ(-1, outsideByOneUlp);
    // circle: clockwise
    EXPECT_EQ(-1, clockwise);
}

TEST(PlanarGeometryTest, otherPredicates)
{
    // 1. Arrange
    const Vector2Dd origin(0.0, 0.0);
    const Vector2Dd right(1.0, 0.0);
    const _PlanarTriangle triangle(origin, Vector2Dd(2.0, 0.0), Vector2Dd(0.0, 2.0));

    // Action
    const int rightAngle = _PlanarPredicates::angle(right, origin, Vector2Dd(0.0, 1.0));
    const int acuteAngle = _PlanarPredicates::angle(right, origin, Vector2Dd(1e-300, 1.0));
    const int obtuseAngle = _PlanarPredicates::angle(right, origin, Vector2Dd(-1e-300, 1.0));
    const int equalDistance = _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(5.0, 0.0));
    const int closerByOneUlp = _PlanarPredicates::compareDistance(origin, Vector2Dd(3.0, 4.0), Vector2Dd(above(5.0), 0.0));
    const int onTheLine = _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(3.0, 3.0)), triangle);
    const int toTheRight = _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(origin, Vector2Dd(0.0, 1.0)), triangle);
    const int toTheLeft = _PlanarPredicates::sideOfCircumcenter(_PlanarSegment(Vector2Dd(0.0, 1.0), origin), triangle);

    // Assert
    // angle: right
    EXPECT_EQ(0, rightAngle);
    // angle: acute
    EXPECT_EQ(1, acuteAngle);
    // angle: obtuse
    EXPECT_EQ(-1, obtuseAngle);

    // distance: equal
    EXPECT_EQ(0, equalDistance);
    // distance: closer by 1 ulp
    EXPECT_EQ(-1, closerByOneUlp);

    // circumcenter: on the line
    EXPECT_EQ(0, onTheLine);
    // circumcenter: to the right
    EXPECT_EQ(-1, toTheRight);
    // circumcenter: to the left
    EXPECT_EQ(1, toTheLeft);
}

static void checkCrossing(const _PlanarSegment& segment, const _PlanarSegment& other, const Vector2Dd& expected,
    const char* message)
{
    const long previousFailures = VitralTestCase::failures();
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(segment, other) == expected);
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(other, segment) == expected);
    EXPECT_TRUE(_PlanarConstructions::closestToCrossing(
        _PlanarSegment(segment.getTarget(), segment.getSource()), other) == expected);
    if (VitralTestCase::failures() != previousFailures) {
        printf("  in %s\n", message);
    }
}

TEST(PlanarGeometryTest, crossing)
{
    // Action / Assert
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

    // Action
    // intersection: parallel segments
    const BOOLEAN intersected = _PlanarConstructions::intersect(
        _PlanarSegment(Vector2Dd(0.0, 0.0), Vector2Dd(1.0, 0.0)),
        _PlanarSegment(Vector2Dd(0.0, 1.0), Vector2Dd(1.0, 1.0)), point);

    // Assert
    EXPECT_TRUE(!intersected && point == Vector2Dd(5.0, 5.0));
}

VITRAL_TEST_MAIN()
