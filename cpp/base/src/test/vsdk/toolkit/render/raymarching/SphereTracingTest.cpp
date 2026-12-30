#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static SimpleBody* newBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    return body;
}

static RaymarchingConfiguration sphereTracing(bool convexity)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::SPHERE_TRACING);
    configuration.setConvexityUsed(convexity);
    return configuration;
}

/** Scratch of the queries of a test */
struct Query {
    RayQueryWorkspace workspace;
    RayHit hit;
    RayHit scratch;
    Query() : hit(RayHit::DETAIL_NONE, false), scratch(RayHit::DETAIL_NONE, false) {}

    bool closestHit(const RaymarchingIntersector& marcher, const Ray& ray)
    {
        return marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
    }
    long long steps() { return workspace.getRaymarchingStatistics().getSteps(); }
};

/** @return the steps of 3000 random rays, whose hits must be the analytic ones */
static long long expectAnalyticHits(SimpleBody* body, bool convexity)
{
    // 1. Arrange
    SimpleScene scene;
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    body->setScale(Vector3Dd(0.8, 1.2, 1));
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, sphereTracing(convexity));
    Query query;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    java::Random random(9);
    int hits = 0;
    int misses = 0;
    int different = 0;
    int imprecise = 0;

    // Action
    for ( int i = 0; i < 3000; i++ ) {
        const double angle = 2 * 3.14159265358979 * random.nextDouble();
        const Vector3Dd origin(4 * java::Math::cos(angle), 4 * java::Math::sin(angle), 6 * random.nextDouble() - 3);
        const Vector3Dd target(3 * random.nextDouble() - 1.5, 3 * random.nextDouble() - 1.5, 3 * random.nextDouble() - 1.5);
        const Ray ray(origin, target.subtract(origin));
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &query.scratch, &query.workspace);
        const bool found = query.closestHit(marcher, ray);
        hits += expected && found ? 1 : 0;
        misses += !expected && !found ? 1 : 0;
        if ( found ) {
            const double t = query.hit.getHitDistance();
            const double distance = body->signedDistance(origin.add(ray.getDirection().multiply(t)));
            imprecise += java::Math::abs(distance) > RaymarchingConfiguration::DEFAULT_PRECISION * t ? 1 : 0;
            // Along a ray that grazes the surface the error is greater than the precision
            different += expected && java::Math::abs(t - analytic.getHitDistance()) > 1e-3 ? 1 : 0;
        }
        different += expected && !found ? 1 : 0;
    }

    // Assert
    EXPECT_EQ(0, different);
    EXPECT_EQ(0, imprecise);
    EXPECT_LE(3000 - hits - misses - different, 2); // Rays closer to the surface than the precision
    EXPECT_GT(hits, 500);
    EXPECT_GT(misses, 300);
    EXPECT_EQ(0, query.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
    return query.steps();
}

TEST(SphereTracingTest, given_convexSolids_when_marching_then_hitsAreTheAnalyticOnesInFewerSteps)
{
    Geometry* (*create[4])() = {
        [] () -> Geometry* { return new Sphere(0.9); },
        [] () -> Geometry* { return new Box(1.2, 1.5, 0.8); },
        [] () -> Geometry* { return new Cone(0.9, 0.3, 1.2); },
        [] () -> Geometry* { return new Tube(0, 0.8, 1.1); }};
    for ( int i = 0; i < 4; i++ ) {
        SCOPED_TRACE(i);
        const long long simple = expectAnalyticHits(newBody(create[i](), Vector3Dd()), false);
        const long long convex = expectAnalyticHits(newBody(create[i](), Vector3Dd()), true);
        EXPECT_LT(3 * convex, 2 * simple);
    }
}

TEST(SphereTracingTest, given_otherSolids_when_marching_then_hitsAreTheAnalyticOnes)
{
    expectAnalyticHits(newBody(new Torus(1, 0.35), Vector3Dd()), true);
    expectAnalyticHits(newBody(new Tube(0.6, 0.9, 1.1), Vector3Dd()), true);
    expectAnalyticHits(newBody(new Arrow(1.1, 0.7, 0.3, 0.8), Vector3Dd()), true);
}

TEST(SphereTracingTest, given_csgBodies_when_marching_then_hitsAreTheAnalyticOnes)
{
    const CsgOperation operations[3] = {CsgOperation::UNION, CsgOperation::INTERSECTION, CsgOperation::DIFFERENCE};
    for ( int i = 0; i < 3; i++ ) {
        SCOPED_TRACE(i);
        CsgBody* body = new CsgBody(operations[i], CsgBodyEvaluator::ROTH);
        body->addLeaf(0, newBody(new Box(1.6, 1.6, 1.6), Vector3Dd()));
        body->addLeaf(0, newBody(new Sphere(1), Vector3Dd(0.3, 0.2, 0.1)));
        expectAnalyticHits(body, true);
    }
}

TEST(SphereTracingTest, given_halfSpace_when_marching_then_parallelRaysEndAtOnce)
{
    // 1. Arrange
    SimpleScene scene;
    scene.addBody(newBody(new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd()));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector convex(prepared, sphereTracing(true));
    const RaymarchingIntersector simple(prepared, sphereTracing(false));
    const Ray parallel(Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 0));
    const Ray sloped(Vector3Dd(0, 0, 1), Vector3Dd(1000, 0, -1));
    Query first;
    Query second;
    Query third;

    // Action
    const bool parallelFound = first.closestHit(convex, parallel);
    const bool slopedFound = second.closestHit(convex, sloped);
    const bool simpleFound = third.closestHit(simple, parallel);

    // Assert
    EXPECT_FALSE(parallelFound);
    EXPECT_LE(first.steps(), 2);
    EXPECT_TRUE(slopedFound);
    EXPECT_NEAR(java::Math::sqrt(1000001.0), second.hit.getHitDistance(), 0.2);
    EXPECT_LE(second.steps(), 4);
    EXPECT_FALSE(simpleFound);
    EXPECT_EQ(1, third.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
}

TEST(SphereTracingTest, given_rayFromInsideOrOnTheSurface_when_marching_then_itFindsTheExitOrLeaves)
{
    // 1. Arrange
    SimpleScene scene;
    scene.addBody(newBody(new Box(2, 2, 2), Vector3Dd()));
    scene.addBody(newBody(new Sphere(1), Vector3Dd(5, 0, 0)));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, sphereTracing(true));
    Query query;

    // Action
    const bool exitFound = query.closestHit(marcher, Ray(Vector3Dd(0.5, 0.1, 0), Vector3Dd(1, 0, 0)));

    // Assert
    EXPECT_TRUE(exitFound);
    EXPECT_EQ(0, query.hit.getInstanceIndex());
    EXPECT_NEAR(0.5, query.hit.getHitDistance(), 1e-6);

    // Action
    const bool nextFound = query.closestHit(marcher, Ray(Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0)));

    // Assert
    EXPECT_TRUE(nextFound);
    EXPECT_EQ(1, query.hit.getInstanceIndex());
    EXPECT_NEAR(3, query.hit.getHitDistance(), 1e-6);
}
