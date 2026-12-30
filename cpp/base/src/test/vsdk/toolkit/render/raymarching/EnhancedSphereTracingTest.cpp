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
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static const double TOLERANCE = 1e-3; // Of a hit at a distance of 1

static SimpleBody* newBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    return body;
}

static RaymarchingConfiguration enhanced(double relaxation, bool convexity)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::ENHANCED_SPHERE_TRACING);
    configuration.setClarityProportion(TOLERANCE);
    configuration.setRelaxation(relaxation);
    configuration.setConvexityUsed(convexity);
    return configuration;
}

/** Scratch of the queries of a test */
struct EnhancedQuery {
    RayQueryWorkspace workspace;
    RayHit hit;
    RayHit scratch;
    EnhancedQuery() : hit(RayHit::DETAIL_NONE, false), scratch(RayHit::DETAIL_NONE, false) {}

    bool closestHit(const RaymarchingIntersector& marcher, const Ray& ray)
    {
        return marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
    }
    long long steps() { return workspace.getRaymarchingStatistics().getSteps(); }
};

/** @return the steps of 3000 random rays, which must find what the analytic ones do, up to the tolerance */
static long long expectHitsNearTheSurface(Geometry* geometry, double relaxation, bool convexity)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = newBody(geometry, Vector3Dd());
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, enhanced(relaxation, convexity));
    EnhancedQuery query;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    java::Random random(9);
    int lost = 0;
    int far = 0;
    int late = 0;
    int false_ = 0;
    int hits = 0;

    // Action
    for ( int i = 0; i < 3000; i++ ) {
        const double angle = 2 * 3.14159265358979 * random.nextDouble();
        const Vector3Dd origin(4 * java::Math::cos(angle), 4 * java::Math::sin(angle), 6 * random.nextDouble() - 3);
        const Vector3Dd target(3 * random.nextDouble() - 1.5, 3 * random.nextDouble() - 1.5, 3 * random.nextDouble() - 1.5);
        const Ray ray(origin, target.subtract(origin));
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &query.scratch, &query.workspace);
        const bool found = query.closestHit(marcher, ray);
        lost += expected && !found ? 1 : 0;
        if ( found ) {
            const double t = query.hit.getHitDistance();
            const double distance = body->signedDistance(origin.add(ray.getDirection().multiply(t)));
            hits++;
            far += java::Math::abs(distance) > 1.01 * TOLERANCE * t ? 1 : 0;
            late += expected && t > analytic.getHitDistance() + 1e-6 ? 1 : 0;
            false_ += !expected ? 1 : 0;
        }
    }

    // Assert
    EXPECT_EQ(0, lost);
    EXPECT_EQ(0, far);
    EXPECT_EQ(0, late); // The relaxation jumped nothing
    EXPECT_LT(false_, 30); // They pass closer than the tolerance
    EXPECT_GT(hits, 200);
    EXPECT_EQ(0, query.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
    return query.steps();
}

TEST(EnhancedSphereTracingTest, given_solids_when_relaxing_then_nothingIsJumpedInFewerSteps)
{
    Geometry* (*create[4])() = {
        [] () -> Geometry* { return new Sphere(0.9); },
        [] () -> Geometry* { return new Box(1.2, 1.5, 0.02); },
        [] () -> Geometry* { return new Torus(1, 0.05); },
        [] () -> Geometry* { return new Tube(0.88, 0.9, 1.1); }};
    long long allSimple = 0;
    long long allRelaxed = 0;
    for ( int i = 0; i < 4; i++ ) {
        SCOPED_TRACE(i);
        const long long simple = expectHitsNearTheSurface(create[i](), 1, false);
        const long long relaxed = expectHitsNearTheSurface(create[i](), 1.2, false);
        expectHitsNearTheSurface(create[i](), 1.9, false);
        // Towards a sphere alone there is nothing to save, and the checks cost some steps
        EXPECT_LT(relaxed, 1.01 * simple);
        allSimple += simple;
        allRelaxed += relaxed;
    }
    EXPECT_LT(allRelaxed, allSimple);
}

TEST(EnhancedSphereTracingTest, given_convexSolids_when_marching_then_hitsAreNearTheSurface)
{
    expectHitsNearTheSurface(new Sphere(0.9), 1.2, true);
    expectHitsNearTheSurface(new Box(1.2, 1.5, 0.8), 1.2, true);
    expectHitsNearTheSurface(new Cone(0.9, 0.3, 1.2), 1.2, true);
}

TEST(EnhancedSphereTracingTest, given_rayInsideConvexSolid_when_marching_then_theExitIsThatOfTheForwardMarch)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = newBody(new Cone(1, 0.6, 1.5), Vector3Dd(0, 0, -0.7));
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector backward(prepared, enhanced(1.2, true));
    const RaymarchingIntersector forward(prepared, enhanced(1.2, false));
    EnhancedQuery first;
    EnhancedQuery second;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    java::Random random(5);

    // Action
    for ( int i = 0; i < 1000; i++ ) {
        const Vector3Dd origin(random.nextDouble() - 0.5, random.nextDouble() - 0.5, random.nextDouble() - 0.5);
        const Vector3Dd direction(random.nextDouble() - 0.5, random.nextDouble() - 0.5, random.nextDouble() - 0.5);
        const Ray ray(origin, direction);
        const bool backwardFound = first.closestHit(backward, ray);
        const bool forwardFound = second.closestHit(forward, ray);
        prepared.closestHit(ray, VSDK::EPSILON, &analytic, &first.scratch, &first.workspace);

        // Assert
        ASSERT_TRUE(backwardFound);
        ASSERT_TRUE(forwardFound);
        ASSERT_NEAR(analytic.getHitDistance(), first.hit.getHitDistance(), 0.05);
        ASSERT_NEAR(analytic.getHitDistance(), second.hit.getHitDistance(), 0.05);
    }
    EXPECT_LT(2 * first.steps(), second.steps());
}

TEST(EnhancedSphereTracingTest, given_neighborRays_when_marching_then_theDistancesOfTheHitsAreTheTolerance)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = newBody(new Torus(1, 0.35), Vector3Dd(4, 0, 0));
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0, 0.3, 0)); // It does not touch its box at the hits
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, enhanced(1.2, true));
    EnhancedQuery query;
    double last = 0;

    // Action
    for ( int i = 0; i < 50; i++ ) {
        const Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(1, 0.002 * i, 0));
        ASSERT_TRUE(query.closestHit(marcher, ray));
        const double t = query.hit.getHitDistance();

        // Assert: three iterations leave a small error, which grows with the slope, but no jumps
        const double relative = body->signedDistance(ray.getDirection().multiply(t)) / (TOLERANCE * t);
        EXPECT_NEAR(1, relative, 0.06);
        EXPECT_NEAR(i == 0 ? relative : last, relative, 0.005);
        last = relative;
    }
}

TEST(EnhancedSphereTracingTest, given_stepLimit_when_grazing_then_theHitIsTheBestPosition)
{
    // 1. Arrange
    SimpleScene scene;
    scene.addBody(newBody(new Sphere(1), Vector3Dd(4, 0, 0)));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration configuration = enhanced(1, false);
    configuration.setMaximumSteps(4);
    const RaymarchingIntersector limited(prepared, configuration);
    configuration.setMaximumSteps(1000);
    const RaymarchingIntersector complete(prepared, configuration);
    const Ray ray(Vector3Dd(0, 1.05, 0), Vector3Dd(1, 0, 0));
    EnhancedQuery query;
    EnhancedQuery other;

    // Action
    const bool found = query.closestHit(limited, Ray(Vector3Dd(0, 0.99, 0), Vector3Dd(1, 0, 0)));
    const double light = limited.transmittance(ray, VSDK::EPSILON, 100, &query.scratch, &query.workspace, false);
    const bool completeFound = other.closestHit(complete, ray);

    // Assert
    EXPECT_TRUE(found);
    EXPECT_NEAR(3.86, query.hit.getHitDistance(), 1);
    EXPECT_GE(query.workspace.getRaymarchingStatistics().getRaysAtStepLimit(), 1);
    EXPECT_EQ(1, light); // An abandoned ray gives no shadow
    EXPECT_FALSE(completeFound);
}

TEST(EnhancedSphereTracingTest, given_rayFromAHit_when_marching_then_itDoesNotHitThatSurface)
{
    // 1. Arrange
    SimpleScene scene;
    scene.addBody(newBody(new Sphere(1), Vector3Dd(4, 0, 0)));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration configuration = enhanced(1.2, true);
    configuration.setEye(Vector3Dd(0, 0, 0));
    const RaymarchingIntersector marcher(prepared, configuration);
    EnhancedQuery query;
    java::Random random(3);

    // Action
    for ( int i = 0; i < 500; i++ ) {
        const Vector3Dd direction = Vector3Dd(4, 1.8 * random.nextDouble() - 0.9, 0).normalized();
        ASSERT_TRUE(query.closestHit(marcher, Ray(Vector3Dd(0, 0, 0), direction)));
        const Vector3Dd p = direction.multiply(query.hit.getHitDistance());
        const Vector3Dd normal = p.subtract(Vector3Dd(4, 0, 0)).normalized();
        const Vector3Dd reflected = direction.subtract(normal.multiply(2 * normal.dotProduct(direction)));
        const bool reflectedFound = query.closestHit(marcher, Ray(p, reflected));
        const bool insideFound = query.closestHit(marcher, Ray(p, normal.multiply(-1)));

        // Assert
        ASSERT_FALSE(reflectedFound);
        ASSERT_TRUE(insideFound);
        ASSERT_NEAR(2, query.hit.getHitDistance(), 0.02);
    }
}
