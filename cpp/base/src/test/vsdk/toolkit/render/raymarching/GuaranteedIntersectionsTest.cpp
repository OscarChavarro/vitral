#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctree.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctreeSet.h"
#include "vsdk/toolkit/render/raymarching/IntervalRaySearch.h"
#include "vsdk/toolkit/render/raymarching/LipschitzRaySearch.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static BlobSolid* createBlob()
{
    BlobSolid* blob = new BlobSolid(0.6, true);
    blob->addComponent(BlobComponent(Vector3Dd(-0.5, 0, -0.2), 1.3, 1));
    blob->addComponent(BlobComponent(Vector3Dd(0.5, 0, -0.2), 1.3, 1));
    blob->addComponent(BlobComponent(Vector3Dd(0, 0, 0.7), 1.0, 1));
    blob->addComponent(BlobComponent(Vector3Dd(0, -0.9, 0), 0.7, -0.6));
    return blob;
}

static PolynomialSurface* createTorus()
{
    PolynomialSurface* torus = new PolynomialSurface(4, true);
    const double terms[10][4] = {{1, 4, 0, 0}, {1, 0, 4, 0}, {1, 0, 0, 4}, {2, 2, 2, 0}, {2, 2, 0, 2}, {2, 0, 2, 2},
        {-3.2, 2, 0, 0}, {-3.2, 0, 2, 0}, {2.56, 0, 0, 2}, {1.6384, 0, 0, 0}};
    for ( int i = 0; i < 10; i++ ) {
        torus->getCoefficients()[PolynomialSurface::getTermIndex(4, (int)terms[i][1], (int)terms[i][2],
            (int)terms[i][3])] = terms[i][0];
    }
    return torus;
}

/** The first hits of random rays, by marching and by the analytic queries */
static void expectAnalyticHits(Geometry* geometry, RaymarchingMethod method, bool placed, bool pruned, double extent)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    if ( placed ) {
        body->setPosition(Vector3Dd(0.3, -0.2, 0.1));
        body->setScale(Vector3Dd(0.7, 1.4, 1));
        body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    }
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration configuration;
    configuration.setMethod(method);
    const SurfaceOctreeSet octrees(prepared, 3, method == RaymarchingMethod::INTERVAL_ARITHMETIC);
    const RaymarchingIntersector marcher(prepared, configuration, pruned ? &octrees : nullptr);
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit analytic(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);
    java::Random random(5);
    int hits = 0;
    int misses = 0;
    int different = 0;

    // Action
    for ( int i = 0; i < 3000; i++ ) {
        const Vector3Dd origin(extent * (2 * random.nextDouble() - 1), extent * (2 * random.nextDouble() - 1),
            extent * (2 * random.nextDouble() - 1));
        const Vector3Dd target(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1);
        const Ray ray(origin, target.subtract(origin));
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &scratch, &workspace);
        const bool found = marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
        hits += expected && found ? 1 : 0;
        misses += !expected && !found ? 1 : 0;
        if ( expected != found ||
             (found && java::Math::abs(hit.getHitDistance() - analytic.getHitDistance()) > 1e-6) ) {
            different++;
        }
    }

    // Assert
    EXPECT_EQ(0, different);
    EXPECT_GT(hits, 1000);
    EXPECT_GT(misses, 100);
    EXPECT_EQ(0, workspace.getRaymarchingStatistics().getRaysAtStepLimit());
}

static void expectAnalyticHitsInAllCases(Geometry* (*create)(), double extent)
{
    for ( int i = 0; i < 8; i++ ) {
        SCOPED_TRACE(i);
        expectAnalyticHits(create(), (i & 4) != 0 ? RaymarchingMethod::INTERVAL_ARITHMETIC :
            RaymarchingMethod::GUARANTEED_INTERSECTIONS, (i & 1) != 0, (i & 2) != 0, extent);
    }
}

static Geometry* newSphere() { return new Sphere(0.8); }
static Geometry* newHalfSpace() { return new PlanarHalfSpace(0.3, -0.2, 1, 0.1); }
static Geometry* newEllipsoid() { return new QuadricSurface(Vector3Dd(1, 2.25, 4), Vector3Dd(), Vector3Dd(), -1); }
static Geometry* newHyperboloid() { return new QuadricSurface(Vector3Dd(1, 1, -0.6), Vector3Dd(), Vector3Dd(), -0.36); }
static Geometry* newSaddle() { return new QuadricSurface(Vector3Dd(1, -1, 0), Vector3Dd(), Vector3Dd(0, 0, -1), 0); }
static Geometry* newTorus() { return createTorus(); }
static Geometry* newBlob() { return createBlob(); }

TEST(GuaranteedIntersectionsTest, given_sphereAndHalfSpace_when_marching_then_hitsAreTheAnalyticOnes)
{
    expectAnalyticHitsInAllCases(newSphere, 3);
    expectAnalyticHitsInAllCases(newHalfSpace, 3);
}

TEST(GuaranteedIntersectionsTest, given_quadrics_when_marching_then_hitsAreTheAnalyticOnes)
{
    expectAnalyticHitsInAllCases(newEllipsoid, 3);
    expectAnalyticHitsInAllCases(newHyperboloid, 3);
    expectAnalyticHitsInAllCases(newSaddle, 3);
}

TEST(GuaranteedIntersectionsTest, given_polynomial_when_marching_then_hitsAreTheAnalyticOnes)
{
    expectAnalyticHitsInAllCases(newTorus, 3);
}

TEST(GuaranteedIntersectionsTest, given_blob_when_marching_then_hitsAreTheAnalyticOnes)
{
    expectAnalyticHitsInAllCases(newBlob, 3);
}

/** What the fixed step misses: figures 2 and 15 of [KALR1989] */
TEST(GuaranteedIntersectionsTest, given_thinSolid_when_marching_then_noRayMissesIt)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new QuadricSurface(Vector3Dd(1, 1, 1e10), Vector3Dd(), Vector3Dd(), -1)); // 2e-5 thick
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration guaranteed;
    RaymarchingConfiguration intervals;
    RaymarchingConfiguration fixed;
    guaranteed.setMethod(RaymarchingMethod::GUARANTEED_INTERSECTIONS);
    intervals.setMethod(RaymarchingMethod::INTERVAL_ARITHMETIC);
    fixed.setMethod(RaymarchingMethod::FIXED_STEP);
    fixed.setStepSize(0.01);
    const SurfaceOctreeSet octrees(prepared, 3);
    const RaymarchingIntersector marcher(prepared, guaranteed, &octrees);
    const RaymarchingIntersector intervalMarcher(prepared, intervals);
    const RaymarchingIntersector stepper(prepared, fixed);
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);
    java::Random random(3);
    int found = 0;
    int foundByIntervals = 0;
    int foundByStep = 0;

    // Action
    for ( int i = 0; i < 500; i++ ) {
        const Vector3Dd origin(random.nextDouble(), random.nextDouble(), 2 + random.nextDouble());
        const Vector3Dd target(random.nextDouble() - 0.5, random.nextDouble() - 0.5, 0);
        const Ray ray(origin, target.subtract(origin));
        found += marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace) ? 1 : 0;
        foundByIntervals += intervalMarcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace) ? 1 : 0;
        foundByStep += stepper.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace) ? 1 : 0;
    }

    // Assert
    EXPECT_EQ(500, found);
    EXPECT_EQ(500, foundByIntervals);
    EXPECT_LT(foundByStep, 50);
}

class SurfaceOctreeTest : public ::testing::TestWithParam<bool> {};
INSTANTIATE_TEST_SUITE_P(WithIntervals, SurfaceOctreeTest, ::testing::Bool());

TEST_P(SurfaceOctreeTest, given_octree_when_pruning_then_boxesAreFewAndCoverTheSurface)
{
    // 1. Arrange
    const Sphere sphere(1);
    const IntervalField* intervals = GetParam() ? sphere.getIntervalField() : nullptr;
    const SurfaceOctree octree(sphere, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), 5, intervals);
    const SurfaceOctree empty(sphere, Vector3Dd(2, 2, 2), Vector3Dd(3, 3, 3), 2, intervals);
    java::Random random(9);

    // Assert
    EXPECT_EQ(0, empty.getNumberOfLeaves());
    EXPECT_GT(octree.getNumberOfLeaves(), 500);
    EXPECT_LT(octree.getNumberOfLeaves(), 32 * 32 * 32 / 4);
    for ( int i = 0; i < 1000; i++ ) {
        // Action: a ray through a point of the surface
        const Vector3Dd point = Vector3Dd(random.nextDouble() - 0.5, random.nextDouble() - 0.5,
            random.nextDouble() - 0.5).normalized();
        const Vector3Dd origin(3 * random.nextDouble(), 3, 3 * random.nextDouble() - 1);
        SurfaceOctree::Traversal boxes(octree, origin, point.subtract(origin), 0, 10);
        double nearT;
        double farT;
        double previous = 0;
        bool covered = false;
        while ( boxes.next(nearT, farT) ) {
            // Assert: in order, and one of them has the point
            EXPECT_GE(nearT, previous - 1e-12);
            previous = nearT;
            covered = covered || (nearT <= 1 + 1e-9 && farT >= 1 - 1e-9);
        }
        EXPECT_TRUE(covered);
    }
}

TEST(GuaranteedIntersectionsTest, given_touchingRayAndStepLimit_when_searching_then_thereIsNoCrossing)
{
    // 1. Arrange
    const Sphere sphere(1);
    LipschitzRaySearch touching(sphere, Vector3Dd(-3, 0, 1), Vector3Dd(1, 0, 0), 0, 10000);
    IntervalRaySearch touchingIntervals(sphere, Vector3Dd(-3, 0, 1), Vector3Dd(1, 0, 0), 0, 10000);
    LipschitzRaySearch limited(sphere, Vector3Dd(-3, 0, 0.5), Vector3Dd(1, 0, 0), 0, 2);

    // Action
    const bool touchingEnded = touching.search(0, 10);
    const bool limitedEnded = limited.search(0, 10);

    // Assert
    EXPECT_FALSE(touchingEnded);
    EXPECT_FALSE(touchingIntervals.search(0, 10));
    EXPECT_LT(touchingIntervals.getSteps(), 1000);
    EXPECT_LT(touching.getSteps(), 1000);
    EXPECT_TRUE(limitedEnded);
    EXPECT_GT(limited.getHitT(), 1e300);
    EXPECT_LT(limited.getAbandonedT(), 10);
    EXPECT_EQ(2, limited.getSteps());
}
