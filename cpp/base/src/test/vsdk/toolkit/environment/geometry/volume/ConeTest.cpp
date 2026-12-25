#include <cmath>
#include <memory>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/BrepMeasures.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Intersection of rays with cylinders, cones and truncated cones, and their
// boundary representations.
static const double EPSILON = 1.0e-9;
static const double PI = 3.14159265358979323846;

// Bottom and top radii
static const int CASES = 5;
static const double RADII[CASES][2] = {{2, 1}, {1, 2}, {2, 0}, {0, 2}, {1.5, 1.5}};

static void expectNear(const Vector3Dd &actual, const Vector3Dd &expected) {
    EXPECT_NEAR(0.0, actual.subtract(expected).length(), EPSILON);
}

// Pseudorandom number from 0 to 1, the same in every platform.
static double nextRandom(long &seed) {
    seed = (seed * 16807L) % 65521L;
    return (double)seed / 65521.0;
}

// Volume with sign: positive when the faces look outwards.
static double brepVolume(PolyhedralBoundedSolid *solid, double *maximumZ) {
    double sum = 0;
    *maximumZ = -1.0e300;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge *first = face->getBoundariesList().get(j)->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge *he = first;
            do {
                const Vector3Dd a = he->getStartingVertex()->getPosition();
                const Vector3Dd b = he->next()->getStartingVertex()->getPosition();
                sum += first->getStartingVertex()->getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                if ( a.z() > *maximumZ ) *maximumZ = a.z();
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

TEST(ConeTest, HitsTheSideWithTheNormalOfTheSide) {
    for ( int i = 0; i < CASES; i++ ) {
        // 1. Arrange
        // At half height the radius is the mean of both
        const double bottom = RADII[i][0], top = RADII[i][1];
        Cone cone(bottom, top, 2);
        RayHit hit;

        // Action
        const bool hasHit = cone.doIntersectionFirstHit(
            Ray(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0)), &hit);

        // Assert
        EXPECT_TRUE(hasHit);
        expectNear(hit.getPoint(), Vector3Dd((bottom + top) / 2, 0, 1));
        expectNear(hit.getNormal(), Vector3Dd(2, 0, bottom - top).normalized());
    }
}

TEST(ConeTest, NormalsOfTheCapsPointOutwards) {
    // 1. Arrange
    Cone cylinder(1.5, 1.5, 2);
    RayHit fromBelow;
    RayHit fromAbove;

    // Action
    cylinder.doIntersectionFirstHit(Ray(Vector3Dd(0.5, 0, -3), Vector3Dd(0, 0, 1)), &fromBelow);
    cylinder.doIntersectionFirstHit(Ray(Vector3Dd(0.5, 0, 6), Vector3Dd(0, 0, -1)), &fromAbove);

    // Assert
    expectNear(fromBelow.getPoint(), Vector3Dd(0.5, 0, 0));
    expectNear(fromBelow.getNormal(), Vector3Dd(0, 0, -1));
    expectNear(fromAbove.getPoint(), Vector3Dd(0.5, 0, 2));
    expectNear(fromAbove.getNormal(), Vector3Dd(0, 0, 1));
}

TEST(ConeTest, HitsTheSideOppositeToAParallelRay) {
    // 1. Arrange
    // The direction of the line from (1, 0, 0) to the apex (0, 0, 1)
    Cone cone(1, 0, 1);
    RayHit hit;

    // Action
    const bool hasHit = cone.doIntersectionFirstHit(
        Ray(Vector3Dd(0, 0, 0.5), Vector3Dd(-1, 0, 1).normalized()), &hit);

    // Assert
    EXPECT_TRUE(hasHit);
    expectNear(hit.getPoint(), Vector3Dd(-0.25, 0, 0.75));
}

TEST(ConeTest, RejectsInvalidSizes) {
    // 1. Arrange
    Cone flat(1, 1, 0);
    Cone negative(-1, 1, 1);
    const Ray ray(Vector3Dd(5, 0, 0.1), Vector3Dd(-1, 0, 0));
    RayHit hit;

    // Action
    const bool hitsFlat = flat.doIntersectionFirstHit(ray, &hit);
    const bool hitsNegative = negative.doIntersectionFirstHit(ray, &hit);

    // Assert
    EXPECT_FALSE(hitsFlat);
    EXPECT_FALSE(hitsNegative);
}

TEST(ConeTest, HitsAgreeWithTheContainment) {
    long seed = 77;
    for ( int i = 0; i < 1000; i++ ) {
        // 1. Arrange
        Cone cone(RADII[i % CASES][0], RADII[i % CASES][1], 2);
        const double ox = nextRandom(seed), oy = nextRandom(seed), oz = nextRandom(seed);
        const double tx = nextRandom(seed), ty = nextRandom(seed), tz = nextRandom(seed);
        const Vector3Dd origin(8*ox - 4, 8*oy - 4, 8*oz - 3);
        const Vector3Dd target(4*tx - 2, 4*ty - 2, 2*tz);
        const Ray ray(origin, target.subtract(origin));
        const bool inside = cone.doContainmentTest(origin, EPSILON) == Geometry::INSIDE;
        RayHit hit;
        RayHit distanceHit(RayHit::DETAIL_NONE, false);

        // Action
        const bool hasHit = cone.doIntersectionFirstHit(ray, &hit);
        const bool hasDistance = cone.doIntersectionFirstHit(ray, &distanceHit);

        // Assert
        EXPECT_EQ(hasHit, hasDistance);
        if ( inside || cone.doContainmentTest(target, EPSILON) == Geometry::INSIDE ) {
            EXPECT_TRUE(hasHit);
        }
        if ( !hasHit ) continue;
        const double t = hit.getRay()->getT();
        EXPECT_NEAR(t, distanceHit.getHitDistance(), EPSILON);
        EXPECT_EQ((int)Geometry::LIMIT, cone.doContainmentTest(hit.getPoint(), 1.0e-6));
        EXPECT_EQ(inside, (bool)(hit.getNormal().dotProduct(ray.getDirection()) > 0));
    }
}

TEST(ConeTest, ExportsTheVolumeOfTheCone) {
    for ( int i = 0; i < 2*CASES; i++ ) {
        // 1. Arrange
        const double bottom = RADII[i % CASES][0], top = RADII[i % CASES][1];
        Cone cone(bottom, top, 3);
        const double volume = PI*(bottom*bottom + bottom*top + top*top);
        double maximumZ;

        // Action
        PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(60, i < CASES ? 1 : 3);

        // Assert
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
        EXPECT_NEAR(volume, brepVolume(solid, &maximumZ), 0.01*volume);
        EXPECT_NEAR(3.0, maximumZ, EPSILON);
        delete solid;
    }
}

TEST(ConeTest, ExportsTheOpenSideWithTheApexBelow) {
    // 1. Arrange
    Cone cone(0, 2, 3);
    double maximumZ;

    // Action
    PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(12, 1, false);

    // Assert
    EXPECT_EQ(24, (int)solid->getPolygonsList().size());
    EXPECT_NEAR(0.0, brepVolume(solid, &maximumZ), EPSILON);
    EXPECT_NEAR(3.0, maximumZ, EPSILON);
    delete solid;
}

// The following cases have the names of those of Java's ConeTest.
static bool missesFrom(const Cone &cone, const Vector3Dd &origin, const Vector3Dd &direction) {
    RayHit hit;
    return !cone.doIntersectionFirstHit(Ray(origin, direction), &hit);
}

TEST(ConeTest, given_aRayStartingInside_when_intersected_then_hitsWhereItGoesOut) {
    for ( int i = 0; i < CASES; i++ ) {
        // 1. Arrange
        Cone cone(RADII[i][0], RADII[i][1], 2);
        const double radius = (RADII[i][0] + RADII[i][1]) / 2;
        RayHit hit;

        // Action
        const bool hasHit = cone.doIntersectionFirstHit(
            Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 0)), &hit);

        // Assert
        ASSERT_TRUE(hasHit);
        expectNear(hit.getPoint(), Vector3Dd(0, radius, 1));
        EXPECT_GT(hit.getNormal().y(), 0);
    }
}

TEST(ConeTest, given_raysWhichPassBeside_when_intersected_then_noneHits) {
    // 1. Arrange
    Cone cone(1, 0.5, 2);

    // Action / Assert
    EXPECT_TRUE(missesFrom(cone, Vector3Dd(5, 0, 2.1), Vector3Dd(-1, 0, 0)));
    EXPECT_TRUE(missesFrom(cone, Vector3Dd(5, 0, -0.1), Vector3Dd(-1, 0, 0)));
    EXPECT_TRUE(missesFrom(cone, Vector3Dd(0.9, 5, 1), Vector3Dd(0, -1, 0)));
    EXPECT_TRUE(missesFrom(cone, Vector3Dd(5, 0, 1), Vector3Dd(1, 0, 0)));
    EXPECT_TRUE(missesFrom(cone, Vector3Dd(1.5, 0, 5), Vector3Dd(0, 0, -1)));
    EXPECT_EQ(nullptr, cone.doIntersectionFirstHit(
        Ray(Vector3Dd(5, 0, 1), Vector3Dd(1, 0, 0))));
}

TEST(ConeTest, given_anyRadii_when_exportedWithoutCaps_then_theLaminaHasNoVolume) {
    const double radii[3][2] = {{2, 1}, {2, 0}, {0, 2}};
    for ( int i = 0; i < 3; i++ ) {
        // 1. Arrange
        Cone cone(radii[i][0], radii[i][1], 3);

        // Action
        std::unique_ptr<PolyhedralBoundedSolid> solid(
            cone.exportToPolyhedralBoundedSolid(12, 1, false));

        // Assert
        BrepMeasures measures(solid.get());
        std::unique_ptr<double[]> minMax(cone.getMinMax());
        EXPECT_EQ(24, solid->getPolygonsList().size());
        EXPECT_NEAR(0, measures.volume, 1e-9);
        for ( int j = 0; j < 6; j++ ) {
            EXPECT_NEAR(minMax[j], measures.minMax[j], 1e-9) << "bound " << j;
        }
    }
}

TEST(ConeTest, given_aHit_when_theExtraInformationIsAsked_then_itIsTheSameHit) {
    // 1. Arrange
    Cone cone(1, 1, 1);
    cone.setBottomRadius(2);
    cone.setTopRadius(1);
    cone.setHeight(2);
    const Ray ray(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0));

    // Action
    std::unique_ptr<Ray> hitRay(cone.doIntersectionFirstHit(ray));
    ASSERT_NE(nullptr, hitRay);
    RayHit detail;
    cone.doExtraInformation(ray, hitRay->getT(), &detail);

    // Assert
    EXPECT_EQ(2, cone.getBottomRadius());
    EXPECT_EQ(1, cone.getTopRadius());
    EXPECT_EQ(2, cone.getHeight());
    EXPECT_NEAR(3.5, hitRay->getT(), EPSILON);
    expectNear(detail.getPoint(), Vector3Dd(1.5, 0, 1));
}

TEST(ConeTest, given_anyCrossingOfARay_when_theExtraInformationIsAsked_then_itIsThatOfItsDistance) {
    // 1. Arrange
    const Cone cone(2, 1, 2);
    const Ray across(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0));
    const Ray down(Vector3Dd(0.5, 0, 5), Vector3Dd(0, 0, -1));
    const double side = 1/std::sqrt(1.25);
    RayHit entry;
    RayHit exit;
    RayHit top;
    RayHit bottom;

    // Action
    cone.doExtraInformation(across, 3.5, &entry);
    cone.doExtraInformation(across, 6.5, &exit);
    cone.doExtraInformation(down, 3, &top);
    cone.doExtraInformation(down, 5, &bottom);

    // Assert
    expectNear(entry.getPoint(), Vector3Dd(1.5, 0, 1));
    expectNear(entry.getNormal(), Vector3Dd(side, 0, side/2));
    expectNear(exit.getPoint(), Vector3Dd(-1.5, 0, 1));
    expectNear(exit.getNormal(), Vector3Dd(-side, 0, side/2));
    expectNear(top.getPoint(), Vector3Dd(0.5, 0, 2));
    expectNear(top.getNormal(), Vector3Dd(0, 0, 1));
    expectNear(bottom.getPoint(), Vector3Dd(0.5, 0, 0));
    expectNear(bottom.getNormal(), Vector3Dd(0, 0, -1));
}
