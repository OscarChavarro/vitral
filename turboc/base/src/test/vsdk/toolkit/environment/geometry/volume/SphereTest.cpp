#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/Double.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(SphereTest, FirstHitCrossingsAndDetailUseSameParameter) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);
    RayCrossingTestCollector crossings;

    // Action
    const BOOLEAN found = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(-1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, hit.getNormal().x());
    ASSERT_NE(NULL, hit.getRay());
    EXPECT_DOUBLE_EQ(2, hit.getRay()->getDirection().x());

    // Action
    sphere.emitRayCrossings(ray, RayCrossingQuery(0,10), crossings);

    // Assert
    ASSERT_EQ(2L, crossings.roots.size());
    EXPECT_DOUBLE_EQ(crossings.roots.get(0), hit.getHitDistance());

    // Action
    Ray* pointerHit = sphere.doIntersectionFirstHit(ray);

    // Assert
    ASSERT_NE(NULL, pointerHit);
    EXPECT_DOUBLE_EQ(hit.getHitDistance(), pointerHit->getT());
    EXPECT_DOUBLE_EQ(2, pointerHit->getDirection().x());
    delete pointerHit;
}

TEST(SphereTest, InteriorExitAndClippedFarRoot) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const BOOLEAN exitFound = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(exitFound);
    EXPECT_DOUBLE_EQ(0.5, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().x());

    // Action
    ray = ray.withOrigin(Vector3Dd(-3,0,0));
    const BOOLEAN farRootFound = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(1.25,2), &hit);

    // Assert
    ASSERT_TRUE(farRootFound);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.getPoint().x());

    // Action
    const BOOLEAN foundBetweenRoots = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(1.25,1.75), &hit);
    const BOOLEAN foundAtTheRoot = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(2,2), NULL);
    const BOOLEAN foundInInvertedQuery = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(3,2), &hit);

    // Assert
    EXPECT_FALSE(foundBetweenRoots);
    EXPECT_TRUE(foundAtTheRoot);
    EXPECT_FALSE(foundInInvertedQuery);
}

TEST(SphereTest, TangencyAndDistanceOnly) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(-2,1,0), Vector3Dd(1,0,0));
    RayHit hit(RayHit::DETAIL_NONE, FALSE);

    // Action
    const BOOLEAN tangentFound = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    Sphere oblique(Math::sqrt(5.0));
    ASSERT_TRUE(tangentFound);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_EQ(NULL, hit.getRay());

    // Action
    ray.setDirection(Vector3Dd());
    const BOOLEAN foundWithoutDirection = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    EXPECT_FALSE(foundWithoutDirection);

    // Action
    ray = Ray::fromAffine(Vector3Dd(-6,-3,0), Vector3Dd(2,1,0));
    const BOOLEAN obliqueFound = oblique.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(obliqueFound);
    EXPECT_NEAR(2, hit.getHitDistance(), 1e-12);
}

TEST(SphereTest, SceneFastPathAndDetailAgreeForAffineRay) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    Ray ray = Ray::fromAffine(Vector3Dd(7,0,0), Vector3Dd(2,0,0));
    RayHit distance(RayHit::DETAIL_NONE, FALSE);
    RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const BOOLEAN distanceFound = body.doIntersectionFirstHit(ray, &distance);
    const BOOLEAN detailFound = body.doIntersectionFirstHit(ray, &detail);

    // Assert
    ASSERT_TRUE(distanceFound);
    ASSERT_TRUE(detailFound);
    EXPECT_DOUBLE_EQ(1, distance.getHitDistance());
    EXPECT_DOUBLE_EQ(distance.getHitDistance(), detail.getHitDistance());
    EXPECT_DOUBLE_EQ(9, detail.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, detail.getNormal().x());
    ASSERT_NE(NULL, detail.getRay());
    EXPECT_DOUBLE_EQ(2, detail.getRay()->getDirection().x());

    // Action
    ray = ray.withOrigin(Vector3Dd(10,0,0));
    const BOOLEAN innerDistanceFound = body.doIntersectionFirstHit(ray, &distance);
    const BOOLEAN innerDetailFound = body.doIntersectionFirstHit(ray, &detail);

    // Assert
    ASSERT_TRUE(innerDistanceFound);
    ASSERT_TRUE(innerDetailFound);
    EXPECT_DOUBLE_EQ(0.5, distance.getHitDistance());
    EXPECT_DOUBLE_EQ(distance.getHitDistance(), detail.getHitDistance());
    EXPECT_DOUBLE_EQ(11, detail.getPoint().x());
}

TEST(SphereTest, NegativeNonuniformScalePreservesWorldParameter) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const BOOLEAN found = body.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(8, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(-1, hit.getNormal().x());
    ASSERT_NE(NULL, hit.getRay());
    EXPECT_DOUBLE_EQ(2, hit.getRay()->getDirection().x());

    // Action
    ray = ray.withOrigin(Vector3Dd(10,0,0));
    const BOOLEAN innerFound = body.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(innerFound);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(12, hit.getPoint().x());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().x());
}

TEST(SphereTest, InwardShadowBiasFindsTheAnalyticExit) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Vector3Dd surfacePoint(1,0,0);
    const Vector3Dd lightDirection = Vector3Dd(-0.1,1,0).normalized();
    const double bias = 1e-6;
    Ray shadowRay = Ray::fromAffine(surfacePoint.add(lightDirection.multiply(bias)),
        lightDirection);
    RayHit hit(RayHit::DETAIL_NONE, FALSE);

    // Action
    const int containment = sphere.doContainmentTest(shadowRay.getOrigin(), 0);
    const BOOLEAN found = body.doIntersectionFirstHit(shadowRay, &hit);

    // Assert
    EXPECT_EQ(Geometry::INSIDE, containment);
    ASSERT_TRUE(found);
    // On the unit sphere, the other chord endpoint lies at -2*(p dot d).
    const double expectedExit = -2 * surfacePoint.dotProduct(lightDirection) - bias;
    EXPECT_NEAR(expectedExit, hit.getHitDistance(), 1e-12);
    EXPECT_GT(hit.getHitDistance(), bias);
}

TEST(SphereTest, RequestedAndAvailableAreDistinctAndResettable) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(0,0,2), Vector3Dd(0,0,-1));

    // Action
    RayHit hit(RayHit::DETAIL_ALL);

    // Assert
    EXPECT_FALSE(hit.isDetailAvailabilityKnown());

    // Action
    const BOOLEAN found = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());
    EXPECT_EQ(((int)(RayHit::DETAIL_ALL)), hit.getRequiredDetailMask());

    // Action
    RayHit copied(hit);

    // Assert
    EXPECT_TRUE(copied.isDetailAvailabilityKnown());
    EXPECT_EQ(hit.getAvailableDetailMask(), copied.getAvailableDetailMask());

    // Action
    hit.resetForDistanceOnly();

    // Assert
    EXPECT_FALSE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(((int)(RayHit::DETAIL_NONE)), hit.getAvailableDetailMask());
    EXPECT_TRUE(copied.isDetailAvailabilityKnown());
}

/// The hit of a ray from outside along -direction with the unit sphere, asking for its UV
static RayHit sphereHitToward(const Vector3Dd& direction) {
    Sphere sphere(1.0);
    RayHit hit(RayHit::DETAIL_UV, FALSE);
    EXPECT_TRUE(sphere.doIntersectionFirstHit(Ray::fromAffine(direction.multiply(5.0), direction.multiply(-1.0)), &hit));
    return hit;
}

/// u (taken modulo 1) and v of that hit
static void sphereUvToward(const Vector3Dd& direction, double* u, double* v) {
    RayHit hit = sphereHitToward(direction);
    ASSERT_NE(hit.getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
    *u = hit.getU() - Math::floor(hit.getU());
    *v = hit.getV();
}


/// u grows counterclockwise about +Z from the +X meridian, also on the meridian x = 0 and near it
TEST(SphereTest, TextureLongitudeIsContinuousAcrossTheYMeridian) {
    const double expected[4][4] = {
        { 1, 0, 0, 0.0 }, { 0, 1, 0, 0.25 }, { -1, 0, 0, 0.5 }, { 0, -1, 0, 0.75 }
    };
    int i;
    for ( i = 0; i < 4; ++i) {
        double u = 0.0;
        double v = 0.0;
        sphereUvToward(Vector3Dd(expected[i][0], expected[i][1], expected[i][2]), &u, &v);
        EXPECT_NEAR(u, expected[i][3], 1e-12);
        EXPECT_NEAR(v, 0.5, 1e-12);
    }
    // Inside the old [0, EPSILON] strip of x, on both sides of +Y and -Y
    const double xs[3] = { 1e-14, 0.0, -1e-14 };
    for ( i = 0; i < 3; ++i) {
        double u = 0.0;
        double v = 0.0;
        sphereUvToward(Vector3Dd(xs[i], 1, 0).normalized(), &u, &v);
        EXPECT_NEAR(u, 0.25, 1e-9);
        sphereUvToward(Vector3Dd(xs[i], -1, 0).normalized(), &u, &v);
        EXPECT_NEAR(u, 0.75, 1e-9);
    }
}

/// The poles have no longitude: their UV is not available
TEST(SphereTest, PolesHaveNoTextureCoordinates) {
    EXPECT_EQ(sphereHitToward(Vector3Dd(0, 0, 1)).getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
    EXPECT_EQ(sphereHitToward(Vector3Dd(0, 0, -1)).getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
}

VITRAL_TEST_MAIN()
