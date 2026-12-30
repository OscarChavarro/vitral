#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldTestFactory.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/**
What every solid answers to the same questions: where a point is, its limits,
its copies, the queries it does not support, and the detail of a boundary.
C++ counterpart of Java's `SolidContractTest`.
*/
static const double INFINITE = java::Double::POSITIVE_INFINITY;

static java::ArrayList<Vector2Dd> createBase(const double x[], const double y[], int n)
{
    java::ArrayList<Vector2Dd> base;
    for ( int i = 0; i < n; i++ ) {
        base.add(Vector2Dd(x[i], y[i]));
    }
    return base;
}

static Prism createSquarePrism()
{
    const double x[] = { 0, 2, 2, 0 };
    const double y[] = { 0, 0, 2, 2 };
    return Prism(createBase(x, y, 4), 3);
}

// The semiaxes are 1, 2 and 1
static QuadricSurface createEllipsoid()
{
    return QuadricSurface(Vector3Dd(1, 0.25, 1), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), -1);
}

static QuadricSurface createCylinder()
{
    return QuadricSurface(Vector3Dd(1, 1, 0), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), -1);
}

// A sphere of radius sqrt(4 (1 - sqrt(0.5)))
static BlobSolid createBlob()
{
    BlobSolid blob(0.5, false);
    blob.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 2.0, 1.0));
    return blob;
}

static const double BLOB_RADIUS = std::sqrt(4.0 * (1.0 - std::sqrt(0.5)));

static void expectPlaces(Geometry& solid, const Vector3Dd& inside, const Vector3Dd& outside,
    const Vector3Dd& boundary, double tolerance)
{
    const Vector3Dd notANumber(java::Double::NaN, 0, 0);

    EXPECT_EQ(Geometry::INSIDE, solid.doContainmentTest(inside, tolerance));
    EXPECT_EQ(Geometry::OUTSIDE, solid.doContainmentTest(outside, tolerance));
    EXPECT_EQ(Geometry::LIMIT, solid.doContainmentTest(boundary, tolerance));
    EXPECT_EQ(GeometryContainment::Inside, solid.classifyPoint(inside, tolerance));
    EXPECT_EQ(GeometryContainment::Outside, solid.classifyPoint(outside, tolerance));
    EXPECT_EQ(GeometryContainment::Boundary, solid.classifyPoint(boundary, tolerance));
    EXPECT_NE(GeometryContainment::Inside, solid.classifyPoint(notANumber, tolerance));
    EXPECT_NE(GeometryContainment::Boundary, solid.classifyPoint(notANumber, tolerance));
    EXPECT_EQ(GeometryContainment::InvalidInput, solid.classifyPoint(inside, -1));
}

TEST(SolidContractTest, given_points_when_classified_then_bothContainmentQueriesAgree)
{
    // 1. Arrange
    Box box(2, 4, 6);
    Sphere sphere(1);
    Tube tube(0.5, 1, 2);
    Prism prism = createSquarePrism();
    Cone cone(1, 0.5, 2);
    QuadricSurface ellipsoid = createEllipsoid();
    PlanarHalfSpace halfSpace(0, 0, 1, -1);
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    BlobSolid blob = createBlob();

    // Action / Assert
    expectPlaces(box, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 5), Vector3Dd(1, 0, 0), 1e-6);
    expectPlaces(sphere, Vector3Dd(0, 0, 0), Vector3Dd(0, 2, 0), Vector3Dd(0, 0, 1), 1e-6);
    expectPlaces(tube, Vector3Dd(0.75, 0, 1), Vector3Dd(0, 0, 1), Vector3Dd(0.5, 0, 1), 1e-6);
    expectPlaces(prism, Vector3Dd(1, 1, 1), Vector3Dd(3, 1, 1), Vector3Dd(2, 1, 1), 1e-6);
    expectPlaces(cone, Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 2), Vector3Dd(0, 0, 2), 1e-6);
    expectPlaces(ellipsoid, Vector3Dd(0, 1.5, 0), Vector3Dd(0, 3, 0), Vector3Dd(1, 0, 0), 1e-6);
    expectPlaces(halfSpace, Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 2), Vector3Dd(5, 5, 1), 1e-6);
    expectPlaces(field, Vector3Dd(2, 1, 2), Vector3Dd(2, 4, 2), Vector3Dd(1, 0.5, 2), 0);
    expectPlaces(blob, Vector3Dd(0, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(BLOB_RADIUS, 0, 0), 1e-6);
}

static void expectLimits(Geometry& solid, const Vector3Dd& minimum, const Vector3Dd& maximum)
{
    double* mm = solid.getMinMax();
    EXPECT_NEAR(minimum.x(), mm[0], 1e-9);
    EXPECT_NEAR(minimum.y(), mm[1], 1e-9);
    EXPECT_NEAR(minimum.z(), mm[2], 1e-9);
    EXPECT_NEAR(maximum.x(), mm[3], 1e-9);
    EXPECT_NEAR(maximum.y(), mm[4], 1e-9);
    EXPECT_NEAR(maximum.z(), mm[5], 1e-9);
    delete[] mm;
}

static void expectBounds(Geometry& solid, const Vector3Dd& minimum, const Vector3Dd& maximum)
{
    GeometryBounds bounds;
    solid.getBounds(bounds);
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_NEAR(0, bounds.getMinimum().subtract(minimum).length(), 1e-9);
    EXPECT_NEAR(0, bounds.getMaximum().subtract(maximum).length(), 1e-9);
    expectLimits(solid, minimum, maximum);
}

static void expectNoLimits(Geometry& solid)
{
    double* mm = solid.getMinMax();
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_LE(mm[i], -1e308);
        EXPECT_GE(mm[i + 3], 1e308);
    }
    delete[] mm;
}

TEST(SolidContractTest, given_solids_when_limitsAreAsked_then_areTheOnesOfTheirSizes)
{
    // 1. Arrange
    Tube tube(0.5, 1, 2);
    Tube washer(0.5, 1, 0);
    Prism prism = createSquarePrism();
    QuadricSurface ellipsoid = createEllipsoid();
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    Torus torus(2, 0.5);
    VoxelVolume voxels;
    PlanarHalfSpace halfSpace(0, 0, 1, -1);
    QuadricSurface cylinder = createCylinder();
    BlobSolid everywhere(-0.1, false);
    everywhere.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1.0, 1.0));
    BlobSolid blob = createBlob();

    // Action / Assert
    expectBounds(tube, Vector3Dd(-1, -1, 0), Vector3Dd(1, 1, 2));
    expectBounds(washer, Vector3Dd(-1, -1, 0), Vector3Dd(1, 1, 0));
    expectBounds(prism, Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 3));
    expectBounds(ellipsoid, Vector3Dd(-1, -2, -1), Vector3Dd(1, 2, 1));
    expectBounds(field, Vector3Dd(1, 0, 1), Vector3Dd(3, 3.25, 3));
    expectLimits(torus, Vector3Dd(-2.5, -2.5, -0.5), Vector3Dd(2.5, 2.5, 0.5));
    expectLimits(voxels, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    expectNoLimits(halfSpace);
    expectNoLimits(cylinder);
    expectNoLimits(everywhere);
    double* mm = blob.getMinMax();
    EXPECT_LE(mm[0], -BLOB_RADIUS);
    EXPECT_GE(mm[5], BLOB_RADIUS);
    delete[] mm;
}

static void expectSameHits(const Geometry& a, const Geometry& b, const Vector3Dd& center)
{
    int hits = 0;
    for ( int i = 0; i < 60; i++ ) {
        const Vector3Dd origin = center.add(Vector3Dd(9 * std::cos(0.7 * i), 9 * std::sin(0.7 * i),
            9 * std::sin(1.3 * i)));
        const Vector3Dd target = center.add(Vector3Dd(0.6 * std::sin(2.1 * i), 0.6 * std::cos(1.7 * i),
            0.5 * std::sin(0.9 * i)));
        const Ray ray(origin, target.subtract(origin));
        RayHit hitA(RayHit::DETAIL_POINT, false);
        RayHit hitB(RayHit::DETAIL_POINT, false);
        const bool isHitA = a.doIntersectionFirstHit(ray, &hitA);
        const bool isHitB = b.doIntersectionFirstHit(ray, &hitB);
        EXPECT_EQ(isHitA, isHitB);
        if ( isHitA && isHitB ) {
            EXPECT_EQ(hitA.getHitDistance(), hitB.getHitDistance());
            hits++;
        }
    }
    EXPECT_GT(hits, 10);
}

TEST(SolidContractTest, given_solids_when_copied_then_theCopyIsEqualAndIndependent)
{
    // 1. Arrange
    Tube tube(0.25, 1, 2);
    Prism prism = createSquarePrism();
    QuadricSurface ellipsoid = createEllipsoid();
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    BlobSolid blob = createBlob();

    // Action
    Geometry* tubeCopy = tube.copyGeometry();
    Geometry* prismCopy = prism.copyGeometry();
    Geometry* ellipsoidCopy = ellipsoid.copyGeometry();
    Geometry* fieldCopy = field.copyGeometry();
    Geometry* blobCopy = blob.copyGeometry();

    // Assert
    expectSameHits(tube, *tubeCopy, Vector3Dd(0, 0, 1));
    expectSameHits(prism, *prismCopy, Vector3Dd(1, 1, 1));
    expectSameHits(ellipsoid, *ellipsoidCopy, Vector3Dd(0, 0, 0));
    expectSameHits(field, *fieldCopy, Vector3Dd(2, 1, 2));
    expectSameHits(blob, *blobCopy, Vector3Dd(0, 0, 0));

    // Action
    tube.setHeight(8);
    prism.setHeight(9);
    ellipsoid.setSquareX(0.0625);
    field.setHeight(2, 2, 4.5);
    blob.setThreshold(0.9);

    // Assert
    expectLimits(*tubeCopy, Vector3Dd(-1, -1, 0), Vector3Dd(1, 1, 2));
    expectLimits(*prismCopy, Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 3));
    expectLimits(*ellipsoidCopy, Vector3Dd(-1, -2, -1), Vector3Dd(1, 2, 1));
    expectLimits(*fieldCopy, Vector3Dd(1, 0, 1), Vector3Dd(3, 3.25, 3));
    EXPECT_EQ(GeometryContainment::Inside, blobCopy->classifyPoint(Vector3Dd(0.9 * BLOB_RADIUS, 0, 0), 0));
    EXPECT_EQ(GeometryContainment::Outside, blob.classifyPoint(Vector3Dd(0.9 * BLOB_RADIUS, 0, 0), 0));
    delete tubeCopy;
    delete prismCopy;
    delete ellipsoidCopy;
    delete fieldCopy;
    delete blobCopy;
}

// The ray hits the solid at the distance t, where the normal is the one given
static void expectDetail(const Geometry& solid, const Geometry& foreign, const Ray& ray, double t,
    const Vector3Dd& normal)
{
    // 1. Arrange
    RayBoundary boundary;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, true);
    RayHit none(RayHit::DETAIL_POINT, false);
    SimpleBody instance;

    // Action / Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, solid.queryFirstHit(ray, RayCrossingQuery(0, INFINITE), nullptr, &boundary));
    EXPECT_NEAR(t, boundary.getT(), 1e-9);
    ASSERT_EQ(RayFirstHitStatus::Hit, solid.querySurfaceDetail(ray, boundary, &hit));
    EXPECT_NEAR(0, hit.getNormal().subtract(normal).length(), 1e-9);
    EXPECT_NEAR(t, hit.getHitDistance(), 1e-9);

    // Action / Assert: the solid is the exterior of a difference
    boundary.setNormalReversed(true);
    ASSERT_EQ(RayFirstHitStatus::Hit, solid.querySurfaceDetail(ray, boundary, &hit));
    EXPECT_NEAR(0, hit.getNormal().add(normal).length(), 1e-9);

    // Action / Assert: a boundary of another solid, or inside an instance
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, solid.querySurfaceDetail(ray, boundary, nullptr));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput,
        solid.querySurfaceDetail(ray, RayBoundary(boundary.getT(), &foreign), &none));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput,
        solid.querySurfaceDetail(ray, RayBoundary(java::Double::NaN, &solid), &none));
    EXPECT_FALSE(boundary.appendInstance(RayInstanceStep()));
    EXPECT_TRUE(boundary.appendInstance(RayInstanceStep(&instance, Matrix4x4d(), Matrix4x4d())));
    EXPECT_EQ(RayFirstHitStatus::Unsupported, solid.querySurfaceDetail(ray, boundary, &none));
}

TEST(SolidContractTest, given_aBoundary_when_itsDetailIsAsked_then_onlyTheOnesOfTheSolidAreAnswered)
{
    // 1. Arrange
    Sphere foreign(1);
    Tube tube(0.5, 1, 2);
    Prism prism = createSquarePrism();
    Cone cone(1, 1, 2);
    QuadricSurface ellipsoid = createEllipsoid();
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    BlobSolid blob = createBlob();
    PlanarHalfSpace halfSpace(1, 0, 0, -1);
    const Ray fromRight = Ray::fromAffine(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0));
    const Ray towardsCenter = Ray::fromAffine(Vector3Dd(5, 0, 0), Vector3Dd(-1, 0, 0));
    const Vector3Dd right(1, 0, 0);

    // Action / Assert
    expectDetail(tube, foreign, fromRight, 4, right);
    expectDetail(prism, foreign, Ray::fromAffine(Vector3Dd(5, 1, 1), Vector3Dd(-1, 0, 0)), 3, right);
    expectDetail(prism, foreign, Ray::fromAffine(Vector3Dd(1, 1, 5), Vector3Dd(0, 0, -1)), 2, Vector3Dd(0, 0, 1));
    expectDetail(cone, foreign, fromRight, 4, right);
    expectDetail(cone, foreign, Ray::fromAffine(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1)), 3, Vector3Dd(0, 0, 1));
    expectDetail(cone, foreign, Ray::fromAffine(Vector3Dd(0, 0, -5), Vector3Dd(0, 0, 1)), 5, Vector3Dd(0, 0, -1));
    expectDetail(ellipsoid, foreign, towardsCenter, 4, right);
    expectDetail(field, foreign, Ray::fromAffine(Vector3Dd(5, 1, 2), Vector3Dd(-1, 0, 0)), 2, right);
    expectDetail(blob, foreign, towardsCenter, 5 - BLOB_RADIUS, right);
    RayHit none(RayHit::DETAIL_POINT, false);
    EXPECT_EQ(RayFirstHitStatus::Miss, tube.querySurfaceDetail(fromRight, RayBoundary(3.5, &tube), &none));
    EXPECT_EQ(RayFirstHitStatus::Miss, cone.querySurfaceDetail(fromRight, RayBoundary(3.5, &cone), &none));
    EXPECT_EQ(RayFirstHitStatus::Miss, prism.querySurfaceDetail(
        Ray::fromAffine(Vector3Dd(5, 1, 1), Vector3Dd(-1, 0, 0)), RayBoundary(1.5, &prism), &none));
}

static void expectQueryLimits(const Geometry& solid)
{
    // 1. Arrange
    const Ray ray = Ray::fromAffine(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0));
    const Ray withoutDirection = Ray::fromAffine(Vector3Dd(5, 0, 1), Vector3Dd(0, 0, 0));
    const RayCrossingQuery chord(0, 10, 1);
    const RayCrossingQuery notANumber(java::Double::NaN, 10);
    const RayCrossingQuery all(0, 10);
    RaySolidClassification classification;
    RayCrossingTestCollector crossings;

    // Action / Assert
    EXPECT_EQ(RayFirstHitStatus::Unsupported, solid.queryFirstHit(ray, chord, nullptr));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, solid.queryFirstHit(ray, notANumber, nullptr));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, solid.queryFirstHit(withoutDirection, all, nullptr));
    EXPECT_EQ(RayCrossingSupport::Unsupported, solid.emitRayCrossings(ray, chord, crossings));
    EXPECT_EQ(RayCrossingSupport::InvalidInput, solid.emitRayCrossings(ray, notANumber, crossings));
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, solid.classifyRay(ray, chord, classification));
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, solid.classifyRay(ray, notANumber, classification));
    EXPECT_EQ(0, crossings.roots.size());
}

TEST(SolidContractTest, given_queriesWithAMinimumChordOrInvalid_when_asked_then_areNotAnswered)
{
    // 1. Arrange
    Tube tube(0.5, 1, 2);
    Prism prism = createSquarePrism();
    Cone cone(1, 0.5, 2);
    QuadricSurface ellipsoid = createEllipsoid();
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    BlobSolid blob = createBlob();

    // Action / Assert
    expectQueryLimits(tube);
    expectQueryLimits(prism);
    expectQueryLimits(cone);
    expectQueryLimits(ellipsoid);
    expectQueryLimits(field);
    expectQueryLimits(blob);
}

static void expectInvalid(Geometry& solid)
{
    const Ray ray = Ray::fromAffine(Vector3Dd(5, 0.1, 0.2), Vector3Dd(-1, 0, 0));
    GeometryBounds bounds;
    RayHit hit(RayHit::DETAIL_POINT, false);
    RaySolidClassification classification;
    solid.getBounds(bounds);

    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    EXPECT_FALSE(solid.doIntersectionFirstHit(ray, &hit));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, solid.queryFirstHit(ray, RayCrossingQuery(0, 10), nullptr));
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, solid.classifyRay(ray, RayCrossingQuery(0, 10), classification));
    EXPECT_EQ(Geometry::OUTSIDE, solid.doContainmentTest(Vector3Dd(0, 0, 0.5), 1e-6));
    EXPECT_EQ(GeometryContainment::InvalidInput, solid.classifyPoint(Vector3Dd(0, 0, 0.5), 1e-6));
}

TEST(SolidContractTest, given_impossibleSizes_when_asked_then_thereIsNoSolid)
{
    // 1. Arrange
    Tube thick(1, 0.5, 2);
    Tube negative(0.5, 1, -2);
    Tube notANumber(0.5, java::Double::NaN, 2);
    Cone flat(1, 0.5, 0);
    Cone point(0, 0, 1);

    // Action / Assert
    expectInvalid(thick);
    expectInvalid(negative);
    expectInvalid(notANumber);
    EXPECT_EQ(Geometry::OUTSIDE, flat.doContainmentTest(Vector3Dd(0, 0, 0), 1e-6));
    EXPECT_EQ(GeometryContainment::InvalidInput, flat.classifyPoint(Vector3Dd(0, 0, 0), 1e-6));
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, point.queryFirstHit(
        Ray::fromAffine(Vector3Dd(5, 0, 0.5), Vector3Dd(-1, 0, 0)), RayCrossingQuery(0, 10), nullptr));
}

TEST(SolidContractTest, given_basesWhichAreNotAPolygon_when_aPrismIsMade_then_thereIsNoSolid)
{
    // 1. Arrange
    // A crossing, a repeated vertex, an edge that goes back, vertices over
    // other edges (from each side), and a coordinate which is not a number
    const double crossX[] = { 0, 2, 0, 2 };
    const double crossY[] = { 0, 2, 2, 0 };
    const double repeatedX[] = { 0, 0, 2, 2 };
    const double repeatedY[] = { 0, 0, 0, 2 };
    const double backX[] = { 0, 4, 2, 2 };
    const double backY[] = { 0, 0, 0, 2 };
    const double touchX[] = { 0, 4, 4, 2, 0 };
    const double touchY[] = { 0, 0, 3, 0, 3 };
    const double notANumberX[] = { 0, 2, java::Double::NaN, 0 };
    const double notANumberY[] = { 0, 0, 2, 2 };
    java::ArrayList<java::ArrayList<Vector2Dd> > bases;
    bases.add(createBase(crossX, crossY, 4));
    bases.add(createBase(repeatedX, repeatedY, 4));
    bases.add(createBase(backX, backY, 4));
    bases.add(createBase(notANumberX, notANumberY, 4));
    for ( int first = 0; first < 5; first++ ) {
        // The same base from each one of its vertices
        java::ArrayList<Vector2Dd> base;
        for ( int i = 0; i < 5; i++ ) {
            base.add(Vector2Dd(touchX[(first + i) % 5], touchY[(first + i) % 5]));
        }
        bases.add(base);
    }

    // Action / Assert
    for ( int i = 0; i < bases.size(); i++ ) {
        Prism prism(bases.get(i), 2);
        java::ArrayList<int> triangles;
        EXPECT_FALSE(prism.hasValidParameters());
        EXPECT_EQ(0, prism.triangulateBase(triangles));
        expectInvalid(prism);
    }
}

TEST(SolidContractTest, given_aConcavePrism_when_theRayGoesThroughItsReflexVertex_then_thereIsOneInterval)
{
    // 1. Arrange
    const double x[] = { 0, 2, 2, 1, 1, 0 };
    const double y[] = { 0, 0, 1, 1, 2, 2 };
    Prism prism(createBase(x, y, 6), 1);
    const Ray ray = Ray::fromAffine(Vector3Dd(2, -1, 0.5), Vector3Dd(-0.5, 1, 0));
    RaySolidClassification classification;

    // Action
    const RaySolidQueryStatus status = prism.classifyRay(ray, RayCrossingQuery(0, INFINITE), classification);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2, classification.getBoundaries().size());
    EXPECT_NEAR(1, classification.getBoundaries().get(0).getT(), 1e-12);
    EXPECT_NEAR(3, classification.getBoundaries().get(1).getT(), 1e-12);
}

TEST(SolidContractTest, given_raysWhichDoNotCrossAPrism_when_classified_then_onlyTheOnesOverAWallAreIndeterminate)
{
    // 1. Arrange
    Prism prism = createSquarePrism();
    const RayCrossingQuery all(0, INFINITE);
    RaySolidClassification classification;
    RayCrossingTestCollector crossings;
    const Ray above = Ray::fromAffine(Vector3Dd(-5, 1, 4), Vector3Dd(1, 0, 0));
    const Ray alongAWall = Ray::fromAffine(Vector3Dd(2, 1, -5), Vector3Dd(0, 0, 1));

    // Action / Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, prism.classifyRay(above, all, classification));
    EXPECT_EQ(0, classification.getBoundaries().size());
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, prism.classifyRay(alongAWall, all, classification));
    EXPECT_EQ(RayCrossingSupport::Indeterminate, prism.emitRayCrossings(alongAWall, all, crossings));
}

TEST(SolidContractTest, given_aWasher_when_theRayCrossesItsPlane_then_itOnlyTouchesTheRing)
{
    // 1. Arrange
    Tube washer(0.5, 1, 0);
    const RayCrossingQuery all(0, INFINITE);
    const Ray down = Ray::fromAffine(Vector3Dd(0.75, 0, 2), Vector3Dd(0, 0, -1));
    const Ray up = Ray::fromAffine(Vector3Dd(0.75, 0, -2), Vector3Dd(0, 0, 1));
    const Ray throughTheHole = Ray::fromAffine(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, -1));
    const Ray parallel = Ray::fromAffine(Vector3Dd(5, 0, 0), Vector3Dd(-1, 0, 0));
    RayCrossingTestCollector crossings;
    RayHit hit(RayHit::DETAIL_NORMAL, false);

    // Action / Assert
    EXPECT_EQ(RayCrossingSupport::Supported, washer.emitRayCrossings(throughTheHole, all, crossings));
    EXPECT_EQ(RayCrossingSupport::Supported, washer.emitRayCrossings(parallel, all, crossings));
    EXPECT_EQ(0, crossings.roots.size());
    EXPECT_EQ(RayCrossingSupport::Supported, washer.emitRayCrossings(down, all, crossings));
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_NEAR(2, crossings.roots.get(0), 1e-12);
    EXPECT_EQ(RayCrossingKind::Tangent, crossings.kinds.get(0));
    ASSERT_TRUE(washer.doIntersectionFirstHit(down, &hit));
    EXPECT_NEAR(1, hit.getNormal().z(), 1e-12);
    ASSERT_TRUE(washer.doIntersectionFirstHit(up, &hit));
    EXPECT_NEAR(-1, hit.getNormal().z(), 1e-12);
}

TEST(SolidContractTest, given_raysParallelToTheSideOfACone_when_classified_then_theyCrossItOnce)
{
    // 1. Arrange
    // The side goes from (1, 0, 0) to the apex (0, 0, 1)
    Cone cone(1, 0, 1);
    const RayCrossingQuery all(0, INFINITE);
    const Ray upwards = Ray::fromAffine(Vector3Dd(-2, 0, -1.5), Vector3Dd(1, 0, 1));
    const Ray downwards = Ray::fromAffine(Vector3Dd(1, 0, 1.5), Vector3Dd(-1, 0, -1));
    const Ray beside = Ray::fromAffine(Vector3Dd(-2, 1, -1), Vector3Dd(1, 0, 1));
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    const double slant = 1 / std::sqrt(2.0);

    // Action / Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, cone.classifyRay(upwards, all, classification));
    ASSERT_EQ(2, classification.getBoundaries().size());
    EXPECT_NEAR(1.5, classification.getBoundaries().get(0).getT(), 1e-12);
    EXPECT_NEAR(2.25, classification.getBoundaries().get(1).getT(), 1e-12);
    ASSERT_EQ(RaySolidQueryStatus::Supported, cone.classifyRay(downwards, all, classification));
    ASSERT_EQ(2, classification.getBoundaries().size());
    EXPECT_NEAR(0.75, classification.getBoundaries().get(0).getT(), 1e-12);
    EXPECT_NEAR(1.5, classification.getBoundaries().get(1).getT(), 1e-12);
    ASSERT_EQ(RayFirstHitStatus::Hit, cone.queryFirstHit(downwards, all, &hit));
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(slant, 0, slant)).length(), 1e-12);
    ASSERT_EQ(RaySolidQueryStatus::Supported, cone.classifyRay(beside, all, classification));
    EXPECT_EQ(0, classification.getBoundaries().size());
}

TEST(SolidContractTest, given_aRayThroughTheApexOfACone_when_crossed_then_itOnlyTouchesIt)
{
    // 1. Arrange
    Cone cone(1, 0, 1);
    const RayCrossingQuery all(0, INFINITE);
    const Ray throughTheApex = Ray::fromAffine(Vector3Dd(-2, 0, 1), Vector3Dd(1, 0, 0));
    const Ray above = Ray::fromAffine(Vector3Dd(-2, 0, 1.5), Vector3Dd(1, 0, 0));
    RayCrossingTestCollector crossings;

    // Action / Assert
    EXPECT_EQ(RayCrossingSupport::Supported, cone.emitRayCrossings(above, all, crossings));
    EXPECT_EQ(0, crossings.roots.size());
    EXPECT_EQ(RayCrossingSupport::Supported, cone.emitRayCrossings(throughTheApex, all, crossings));
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_NEAR(2, crossings.roots.get(0), 1e-12);
    EXPECT_EQ(RayCrossingKind::Tangent, crossings.kinds.get(0));
}

TEST(SolidContractTest, given_aTorus_when_hit_then_theNormalGoesAwayFromTheRing)
{
    // 1. Arrange
    // Hits on the outer side, over the ring, and on the side of the hole
    Torus torus(2, 0.5);
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action / Assert
    ASSERT_TRUE(torus.doIntersectionFirstHit(Ray(Vector3Dd(5, 0, 0), Vector3Dd(-1, 0, 0)), &hit));
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(1, 0, 0)).length(), 1e-6);
    ASSERT_TRUE(torus.doIntersectionFirstHit(Ray(Vector3Dd(0, 2, 5), Vector3Dd(0, 0, -1)), &hit));
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(0, 0, 1)).length(), 1e-6);
    ASSERT_TRUE(torus.doIntersectionFirstHit(Ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0)), &hit));
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(-1, 0, 0)).length(), 1e-6);
}

// Where the ray leaves the solid through its heights, or -1
static double leavingHeight(const HeightFieldSolid& field, const Ray& ray)
{
    RaySolidClassification classification;
    EXPECT_EQ(RaySolidQueryStatus::Supported,
        field.classifyRay(ray, RayCrossingQuery(0, INFINITE), classification));
    for ( int i = 0; i < classification.getBoundaries().size(); i++ ) {
        if ( classification.getBoundaries().get(i).getSurfaceIndex() == 0 ) {
            return classification.getBoundaries().get(i).getT();
        }
    }
    return -1;
}

TEST(SolidContractTest, given_raysFromBelowTheHills_when_hit_then_theHeightIsTheOneOfThePoint)
{
    // 1. Arrange
    const HeightFieldSolid field = HeightFieldTestFactory::createHills();

    // Action / Assert: vertical and slanted rays, from inside and from below
    for ( int i = 0; i < 200; i++ ) {
        const double y = i % 2 == 0 ? 0.25 : -1;
        const double slope = i % 5 == 0 ? 0 : 0.3;
        const Vector3Dd origin(5 + 0.03 * i, y, 5 + 0.02 * i);
        const Vector3Dd direction(slope * std::cos(0.3 * i), 1, slope * std::sin(0.3 * i));
        const double t = leavingHeight(field, Ray::fromAffine(origin, direction));
        const Vector3Dd p = origin.add(direction.multiply(t));
        EXPECT_GT(t, 0);
        EXPECT_NEAR(field.evaluateHeight(p.x(), p.z()), p.y(), 1e-9);
    }
}

TEST(SolidContractTest, given_heightsOverTheMaximum_when_hit_then_thereIsATopPlane)
{
    // 1. Arrange
    // The heights go from 1 to 4, and the solid ends at 2
    HeightFieldSolid field(5, 5, Vector3Dd(1, 0, 1), Vector3Dd(3, 2, 3));
    for ( int z = 0; z < 5; z++ ) {
        for ( int x = 0; x < 5; x++ ) {
            field.setHeight(x, z, 1.0 + 0.5 * x + 0.25 * z);
        }
    }
    const Ray ray = Ray::fromAffine(Vector3Dd(2.5, 9, 2.5), Vector3Dd(0, -1, 0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action / Assert: a field is not valid beyond its samples
    HeightFieldSolid beyond(5, 5, Vector3Dd(1, 0, 1), Vector3Dd(6, 2, 3));
    EXPECT_FALSE(beyond.isValid());
    EXPECT_EQ(nullptr, beyond.exportToPolyhedralBoundedSolid());
    field.updateBlocks();
    ASSERT_TRUE(field.isValid());
    ASSERT_EQ(RayFirstHitStatus::Hit, field.queryFirstHit(ray, RayCrossingQuery(0, INFINITE), &hit));
    EXPECT_NEAR(2, hit.getPoint().y(), 1e-12);
    EXPECT_NEAR(1, hit.getNormal().y(), 1e-12);
    expectLimits(field, Vector3Dd(1, 0, 1), Vector3Dd(3, 2, 3));
}

TEST(SolidContractTest, given_anAllocator_when_set_then_theValuesAreKept)
{
    // 1. Arrange
    ArrayAllocator* allocator = HeapArrayAllocator::getInstance();
    HeightFieldSolid field = HeightFieldTestFactory::createPlane();
    HeightFieldSolid hills = HeightFieldTestFactory::createHills();
    VoxelVolume voxels;
    const int emptySize = voxels.getSizeInBytes();
    ASSERT_TRUE(voxels.init(4, 3, 2));
    voxels.putVoxel(3, 2, 1, (char)77);

    // Action
    field.setArrayAllocator(allocator);
    voxels.setArrayAllocator(allocator);

    // Assert
    EXPECT_EQ(allocator, field.getArrayAllocator());
    EXPECT_EQ(allocator, voxels.getArrayAllocator());
    EXPECT_NEAR(1.0 + 0.5 * 3 + 0.25 * 2, field.getHeight(3, 2), 1e-6);
    EXPECT_EQ(77, voxels.getVoxel(3, 2, 1));
    EXPECT_GE(voxels.getSizeInBytes(), emptySize + 4 * 3 * 2);
    EXPECT_GT(hills.getSizeInBytes(), field.getSizeInBytes());

    // Action: a new size discards the voxels
    ASSERT_TRUE(voxels.init(5, 5, 5));

    // Assert
    EXPECT_EQ(5, voxels.getZSize());
    EXPECT_EQ(0, voxels.getVoxel(3, 2, 1));
}

TEST(SolidContractTest, given_aVoxel_when_hit_then_theExtraInformationIsTheOneOfItsFace)
{
    // 1. Arrange
    VoxelVolume voxels;
    ASSERT_TRUE(voxels.init(2, 2, 2));
    voxels.setThreshold(10);
    voxels.putVoxel(0, 0, 0, (char)20);
    const Ray ray(Vector3Dd(-5, -0.5, -0.5), Vector3Dd(1, 0, 0));
    const Ray outside(Vector3Dd(-5, 3, -0.5), Vector3Dd(1, 0, 0));
    const Ray diagonal(Vector3Dd(-5, 0, 0), Vector3Dd(1, 5, 0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayHit distance(RayHit::DETAIL_NONE, false);

    // Action
    const bool isHit = voxels.doIntersectionFirstHit(ray, &distance);
    voxels.doExtraInformation(ray, 4, &hit);

    // Assert
    EXPECT_EQ(10, voxels.getThreshold());
    EXPECT_TRUE(isHit);
    EXPECT_NEAR(4, distance.getHitDistance(), 1e-9);
    EXPECT_NEAR(0, hit.getPoint().subtract(Vector3Dd(-1, -0.5, -0.5)).length(), 1e-9);
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(-1, 0, 0)).length(), 1e-9);
    EXPECT_FALSE(voxels.doIntersectionFirstHit(outside, &distance));
    EXPECT_FALSE(voxels.doIntersectionFirstHit(diagonal, &distance));
}

static void expectExport(PolyhedralBoundedSolid* brep, const Vector3Dd& minimum, const Vector3Dd& maximum,
    double tolerance)
{
    ASSERT_NE(nullptr, brep);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(brep, false));
    double* mm = brep->getMinMax();
    EXPECT_NEAR(minimum.x(), mm[0], tolerance);
    EXPECT_NEAR(minimum.y(), mm[1], tolerance);
    EXPECT_NEAR(minimum.z(), mm[2], tolerance);
    EXPECT_NEAR(maximum.x(), mm[3], tolerance);
    EXPECT_NEAR(maximum.y(), mm[4], tolerance);
    EXPECT_NEAR(maximum.z(), mm[5], tolerance);
    delete[] mm;
    delete brep;
}

TEST(SolidContractTest, given_solidsWithoutSizes_when_exported_then_theyUseTheDefaultOnes)
{
    // 1. Arrange
    // The unbounded solids are cut by the cube of half size 3; its grid has
    // cells of 6/16, slightly shifted, and the caps are half a cell inside it
    PlanarHalfSpace halfSpace(0, 0, 1, -1);
    QuadricSurface cylinder = createCylinder();
    QuadricSurface ellipsoid = createEllipsoid();
    BlobSolid blob = createBlob();
    BlobSolid everywhere(-0.1, false);
    everywhere.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1.0, 1.0));
    Torus torus(2, 0.5);

    // Action / Assert
    expectExport(halfSpace.exportToPolyhedralBoundedSolid(), Vector3Dd(-2, -2, 0.5), Vector3Dd(2, 2, 1), 1e-9);
    expectExport(cylinder.exportToPolyhedralBoundedSolid(), Vector3Dd(-1, -1, -3), Vector3Dd(1, 1, 3), 0.25);
    expectExport(ellipsoid.exportToPolyhedralBoundedSolid(), Vector3Dd(-1, -2, -1), Vector3Dd(1, 2, 1), 0.1);
    expectExport(blob.exportToPolyhedralBoundedSolid(), Vector3Dd(-BLOB_RADIUS, -BLOB_RADIUS, -BLOB_RADIUS),
        Vector3Dd(BLOB_RADIUS, BLOB_RADIUS, BLOB_RADIUS), 0.1);
    expectExport(everywhere.exportToPolyhedralBoundedSolid(), Vector3Dd(-3, -3, -3), Vector3Dd(3, 3, 3), 0.25);
    expectExport(torus.exportToPolyhedralBoundedSolid(), Vector3Dd(-2.5, -2.5, -0.5), Vector3Dd(2.5, 2.5, 0.5), 0.1);
}

TEST(SolidContractTest, given_solidsWithoutValidParameters_when_exported_then_thereIsNoBoundary)
{
    // 1. Arrange
    PlanarHalfSpace withoutNormal(0, 0, 0, 1);
    PlanarHalfSpace halfSpace(0, 0, 1, -1);
    QuadricSurface notANumber(Vector3Dd(java::Double::NaN, 1, 1), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), -1);
    BlobSolid withoutThreshold(java::Double::NaN, false);
    withoutThreshold.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1.0, 1.0));

    // Action / Assert
    EXPECT_EQ(nullptr, withoutNormal.exportToPolyhedralBoundedSolid());
    EXPECT_EQ(nullptr, halfSpace.exportToPolyhedralBoundedSolid(0, 1));
    EXPECT_EQ(nullptr, notANumber.exportToPolyhedralBoundedSolid());
    EXPECT_EQ(nullptr, withoutThreshold.exportToPolyhedralBoundedSolid());
    EXPECT_EQ(GeometryContainment::InvalidInput, withoutNormal.classifyPoint(Vector3Dd(0, 0, 0), 0));
    EXPECT_THROW(withoutNormal.doContainmentTest(Vector3Dd(0, 0, 0), 0), java::IllegalStateException);
    EXPECT_THROW(notANumber.doContainmentTest(Vector3Dd(0, 0, 0), 0), java::IllegalStateException);
}

TEST(SolidContractTest, given_coefficients_when_changed_then_theSurfaceIsAnotherOne)
{
    // 1. Arrange
    QuadricSurface quadric(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), 0);
    PlanarHalfSpace halfSpace(0, 0, 1, 0);

    // Action
    quadric.setSquareX(1);
    quadric.setSquareY(2);
    quadric.setSquareZ(3);
    quadric.setMixedXY(4);
    quadric.setMixedXZ(5);
    quadric.setMixedYZ(6);
    quadric.setLinearX(7);
    quadric.setLinearY(8);
    quadric.setLinearZ(9);
    quadric.setConstant(10);
    halfSpace.setA(1);
    halfSpace.setB(2);
    halfSpace.setC(2);
    halfSpace.setD(-9);

    // Assert: at (1, 2, 3) each coefficient has another factor
    EXPECT_NEAR(1.0 + 2 * 4 + 3 * 9 + 4 * 2 + 5 * 3 + 6 * 6 + 7 + 8 * 2 + 9 * 3 + 10,
        quadric.evaluate(Vector3Dd(1, 2, 3)), 1e-12);
    EXPECT_NEAR(1.0 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10, quadric.getSquareX() + quadric.getSquareY() +
        quadric.getSquareZ() + quadric.getMixedXY() + quadric.getMixedXZ() + quadric.getMixedYZ() +
        quadric.getLinearX() + quadric.getLinearY() + quadric.getLinearZ() + quadric.getConstant(), 1e-12);
    // The plane is at the distance 3 of the origin
    EXPECT_EQ(GeometryContainment::Boundary, halfSpace.classifyPoint(Vector3Dd(1, 2, 2), 1e-12));
    EXPECT_EQ(GeometryContainment::Inside, halfSpace.classifyPoint(Vector3Dd(0, 0, 0), 2.9));
    EXPECT_EQ(GeometryContainment::Boundary, halfSpace.classifyPoint(Vector3Dd(0, 0, 0), 3.1));
}
