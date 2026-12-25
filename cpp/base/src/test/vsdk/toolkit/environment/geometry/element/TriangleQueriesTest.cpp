#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"

// Containment, limits and ray queries with special arithmetic of Triangle.

static const Vector3Dd A(0, 0, 0);
static const Vector3Dd B(4, 0, 0);
static const Vector3Dd C(0, 4, 0);

static RayCrossingQuery all() {
    return RayCrossingQuery(0, java::Double::POSITIVE_INFINITY);
}

static RayFirstHitStatus query(const Vector3Dd &origin, const Vector3Dd &direction,
    const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c, const RayCrossingQuery &query) {
    double t;
    double u;
    double v;
    return Triangle::queryIntersection(Ray::fromAffine(origin, direction), a, b, c, query, t, u, v);
}

TEST(TriangleQueriesTest, given_indices_when_readAndSet_then_theyAreKept) {
    // 1. Arrange
    Triangle triangle;
    const Triangle other(4, 5, 6);

    // Action
    triangle.setPoint0(1);
    triangle.setPoint1(2);
    triangle.setPoint2(3);
    triangle.setNormal(Vector3Dd(0, 0, 1));

    // Assert
    EXPECT_STREQ("f < 1, 2, 3 >", triangle.toString().c_str());
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(0, 0, 1), triangle.getNormal()));
    EXPECT_EQ(4, other.getPoint0());
    EXPECT_EQ(5, other.getPoint1());
    EXPECT_EQ(6, other.getPoint2());
    EXPECT_EQ(0, other.getNormal().length());
}

// One point for each of the seven regions, at distance 1 of the triangle
TEST(TriangleQueriesTest, given_aPoint_when_testedForContainment_then_theToleranceIsTheDistance) {
    // 1. Arrange
    static const double POINTS[7][3] = {
        {1, 1, 1}, {2, -1, 0}, {-1, 2, 0}, {2.7071067811865, 2.7071067811865, 0},
        {-0.6, -0.8, 0}, {4.8, -0.6, 0}, {-0.6, 4.8, 0}};

    for ( int i = 0; i < 7; i++ ) {
        const Vector3Dd p(POINTS[i][0], POINTS[i][1], POINTS[i][2]);

        // Action
        const int near = Triangle::containmentTest(A, B, C, p, 1.001);
        const int far = Triangle::containmentTest(A, B, C, p, 0.999);

        // Assert
        EXPECT_EQ(Geometry::LIMIT, near) << i;
        EXPECT_EQ(Geometry::OUTSIDE, far) << i;
    }
}

TEST(TriangleQueriesTest, given_threePoints_when_askingTheLimits_then_theyAreTheBox) {
    // 1. Arrange
    static const double EXPECTED[6] = {-4, -2, -7, 1, 5, 6};
    double mm[6];

    // Action
    Triangle::minMax(Vector3Dd(1, -2, 3), Vector3Dd(-4, 5, 6), Vector3Dd(0, 0, -7), mm);

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], mm[i]);
    }
}

TEST(TriangleQueriesTest, given_aRay_when_intersected_then_thePointIsOnTheTriangle) {
    java::Random random(3);
    for ( int i = 0; i < 1000; i++ ) {
        // 1. Arrange
        const double u = random.nextDouble()*1.4 - 0.2;
        const double v = random.nextDouble()*1.4 - 0.2;
        const Vector3Dd target(4*u, 4*v, 0);
        const double x = random.nextDouble()*4;
        const double y = random.nextDouble()*4;
        const Vector3Dd origin(x, y, 1 + random.nextDouble());
        const Ray ray(origin, target.subtract(origin));

        // Action
        Intersection *hit = Triangle::doIntersectionWithTriangle(ray, A, B, C);

        // Assert
        if ( u < 0 || v < 0 || u + v > 1 ) {
            ASSERT_EQ(nullptr, hit);
        } else {
            ASSERT_NE(nullptr, hit);
            EXPECT_NEAR(0, Vector3Dd::distance(target, hit->getPoint()), 1e-9);
            EXPECT_NEAR(Vector3Dd::distance(target, origin), hit->getT(), 1e-9);
            EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(0, 0, 1), hit->getNormal()));
        }
        delete hit;
    }
}

TEST(TriangleQueriesTest, given_anyCoordinateWhichIsNotFinite_when_queried_then_theInputIsInvalid) {
    const double bad[3] = {java::Double::NaN, java::Double::POSITIVE_INFINITY, java::Double::NEGATIVE_INFINITY};

    for ( int k = 0; k < 45; k++ ) {
        // 1. Arrange
        double c[15] = {1, 1, 5,  0, 0, -1,  0, 0, 0,  4, 0, 0,  0, 4, 0};
        c[k % 15] = bad[k / 15];

        // Action
        const RayFirstHitStatus status = query(
            Vector3Dd(c[0], c[1], c[2]), Vector3Dd(c[3], c[4], c[5]), Vector3Dd(c[6], c[7], c[8]),
            Vector3Dd(c[9], c[10], c[11]), Vector3Dd(c[12], c[13], c[14]), all());

        // Assert
        EXPECT_TRUE(status == RayFirstHitStatus::InvalidInput) << "coordinate " << k;
    }
}

TEST(TriangleQueriesTest, given_aWrongQuery_when_queried_then_itIsReported) {
    // 1. Arrange
    const Vector3Dd origin(1, 1, 5);
    const Vector3Dd down(0, 0, -1);
    RayCrossingQuery wrong[5] = {all(), all(), all(), all(), all()};
    RayCrossingQuery chord = all();
    wrong[0].setMinT(6);
    wrong[0].setMaxT(5);
    wrong[1].setMinT(java::Double::NaN);
    wrong[2].setMaxT(java::Double::NaN);
    wrong[3].setMinimumChordSquared(-1);
    wrong[4].setMinimumExteriorApproach(java::Double::NaN);
    chord.setMinimumChordSquared(1);

    // Action
    const RayFirstHitStatus valid = query(origin, down, A, B, C, all());

    // Assert
    EXPECT_TRUE(valid == RayFirstHitStatus::Hit);
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_TRUE(query(origin, down, A, B, C, wrong[i]) == RayFirstHitStatus::InvalidInput) << i;
    }
    EXPECT_TRUE(query(origin, down, A, B, C, chord) == RayFirstHitStatus::Unsupported);
    EXPECT_TRUE(query(origin, Vector3Dd(), A, B, C, all()) == RayFirstHitStatus::InvalidInput);
}

TEST(TriangleQueriesTest, given_degenerateConfigurations_when_queried_then_theStatusIsConservative) {
    // 1. Arrange
    const Vector3Dd along(1, 0, 0);
    const Vector3Dd down(0, 0, -1);
    const double huge = 1e200;

    // Action
    const RayFirstHitStatus parallel = query(Vector3Dd(-1, 1, 1), along, A, B, C, all());
    const RayFirstHitStatus coplanar = query(Vector3Dd(-1, 1, 0), along, A, B, C, all());
    const RayFirstHitStatus collinear = query(Vector3Dd(1, 0, 5), down, A, B, Vector3Dd(2, 0, 0), all());
    const RayFirstHitStatus overflow =
        query(Vector3Dd(1, 1, 5), down, A, Vector3Dd(huge, 0, 0), Vector3Dd(0, huge, 0), all());
    const RayFirstHitStatus shortDirection =
        query(Vector3Dd(1, 1, 5), Vector3Dd(0, 0, -1e-200), A, B, C, all());

    // Assert
    EXPECT_TRUE(parallel == RayFirstHitStatus::Miss);
    EXPECT_TRUE(coplanar == RayFirstHitStatus::Indeterminate);
    EXPECT_TRUE(collinear == RayFirstHitStatus::Miss);
    EXPECT_TRUE(overflow == RayFirstHitStatus::Indeterminate);
    EXPECT_TRUE(shortDirection == RayFirstHitStatus::Indeterminate);
}

TEST(TriangleQueriesTest, given_collinearPoints_when_askingThePlane_then_thereIsNone) {
    // 1. Arrange
    const Vector3Dd up(0, 0, 3);
    Vector3Dd normal;
    double distance = 0;

    // Action
    const bool collinear = Triangle::supportingPlane(A, B, Vector3Dd(2, 0, 0), 0, normal, distance);
    const bool small = Triangle::supportingPlane(A, B, C, 17, normal, distance);
    const bool valid = Triangle::supportingPlane(A.add(up), B.add(up), C.add(up), 15, normal, distance);

    // Assert
    EXPECT_FALSE(collinear);
    EXPECT_FALSE(small);
    EXPECT_TRUE(valid);
    EXPECT_EQ(1, std::fabs(normal.z()));
    EXPECT_EQ(0, normal.z()*3 + distance);
}
