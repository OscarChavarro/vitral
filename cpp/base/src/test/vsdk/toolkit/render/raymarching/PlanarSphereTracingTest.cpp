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
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

/** Bodies, and the hits of a method without convexity */
class PlanarSphereTracingTest : public ::testing::Test {
  protected:
    SimpleScene scene;
    RayQueryWorkspace workspace;
    RayHit hit;
    RayHit scratch;

    PlanarSphereTracingTest() : hit(RayHit::DETAIL_NONE, false), scratch(RayHit::DETAIL_NONE, false) {}

    SimpleBody* addBody(Geometry* geometry)
    {
        SimpleBody* body = new SimpleBody();
        body->setGeometry(geometry);
        scene.addBody(body);
        return body;
    }

    static RaymarchingConfiguration withMethod(RaymarchingMethod method, double relaxation = 0.9)
    {
        RaymarchingConfiguration configuration;
        configuration.setMethod(method);
        configuration.setConvexityUsed(false);
        configuration.setPlanarRelaxation(relaxation);
        return configuration;
    }

    /** @return the steps to the hit of a ray, or to its end */
    long long stepsOf(const RaymarchingConfiguration& configuration, const Ray& ray, bool expected)
    {
        const PreparedSimpleScene prepared(scene.getSimpleBodies());
        const RaymarchingIntersector marcher(prepared, configuration);
        const long long before = workspace.getRaymarchingStatistics().getSteps();
        EXPECT_EQ(expected, marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace));
        return workspace.getRaymarchingStatistics().getSteps() - before;
    }

    /** @return the steps of 3000 random rays, which must have the analytic hits */
    long long expectAnalyticHits(const RaymarchingConfiguration& configuration)
    {
        const PreparedSimpleScene prepared(scene.getSimpleBodies());
        const RaymarchingIntersector marcher(prepared, configuration);
        RayQueryWorkspace marched;
        RayHit analytic(RayHit::DETAIL_NONE, false);
        java::Random random(9);
        int different = 0;
        int hits = 0;
        for ( int i = 0; i < 3000; i++ ) {
            const double angle = 2 * 3.14159265358979 * random.nextDouble();
            const Vector3Dd origin(4 * java::Math::cos(angle), 4 * java::Math::sin(angle), 6 * random.nextDouble() - 3);
            // One by one: the order of the arguments of a call depends on the compiler
            const double targetZ = 3 * random.nextDouble() - 1.5;
            const double targetY = 3 * random.nextDouble() - 1.5;
            const double targetX = 3 * random.nextDouble() - 1.5;
            const Vector3Dd target(targetX, targetY, targetZ);
            const Ray ray(origin, target.subtract(origin));
            const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &scratch, &marched);
            const bool found = marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &marched);
            hits += found ? 1 : 0;
            different += expected != found ||
                (found && java::Math::abs(hit.getHitDistance() - analytic.getHitDistance()) > 1e-4) ? 1 : 0;
        }
        EXPECT_EQ(0, different);
        EXPECT_GT(hits, 200);
        EXPECT_EQ(0, marched.getRaymarchingStatistics().getRaysAtStepLimit());
        return marched.getRaymarchingStatistics().getSteps();
    }
};

TEST_F(PlanarSphereTracingTest, given_solids_when_marching_then_hitsAreTheAnalyticOnesInFewerSteps)
{
    Geometry* geometries[5] = {new Sphere(0.9), new Box(1.2, 1.5, 0.02), new Torus(1, 0.05), new Torus(0.8, 0.35),
        new Tube(0.88, 0.9, 1.1)};
    for ( int i = 0; i < 5; i++ ) {
        SCOPED_TRACE(i);
        // 1. Arrange
        scene.getSimpleBodies().clear();
        addBody(geometries[i])->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));

        // Action / Assert
        const long long simple = expectAnalyticHits(withMethod(RaymarchingMethod::SPHERE_TRACING));
        const long long planar = expectAnalyticHits(withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING));
        expectAnalyticHits(withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING, 1));
        EXPECT_LT(planar, simple);
    }
}

TEST_F(PlanarSphereTracingTest, given_plane_when_approaching_then_eachDistanceIsTheInferredOne)
{
    // 1. Arrange
    addBody(new PlanarHalfSpace(0, 0, 1, 0));
    const double slope = 0.1;
    const Ray ray(Vector3Dd(0, 0, 1), Vector3Dd(java::Math::sqrt(1 - slope * slope), 0, -slope));

    // Action
    const long long simple = stepsOf(withMethod(RaymarchingMethod::SPHERE_TRACING), ray, true);
    const long long planar = stepsOf(withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING), ray, true);

    // Assert: the distance is multiplied by 1 - slope, or by (1 - 0.9 slope) / (1 + slope), almost its square
    EXPECT_NEAR(10, hit.getHitDistance(), 2e-5);
    EXPECT_GT(simple, 120);
    EXPECT_LT(planar, 0.6 * simple);
}

TEST_F(PlanarSphereTracingTest, given_rayThatLeavesASolid_when_marching_then_itEndsInAFewSteps)
{
    // 1. Arrange
    addBody(new PlanarHalfSpace(0, 0, 1, 0));
    const Ray ray(Vector3Dd(0, 0, 0.001), Vector3Dd(1, 0, 0.02).normalized());

    // Action
    const long long simple = stepsOf(withMethod(RaymarchingMethod::SPHERE_TRACING), ray, false);
    const long long planar = stepsOf(withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING), ray, false);

    // Assert
    EXPECT_GT(simple, 100);
    EXPECT_LT(planar, 0.6 * simple);
}

TEST_F(PlanarSphereTracingTest, given_noRelaxation_when_marching_then_theStepsAreThoseOfSphereTracing)
{
    addBody(new Torus(0.8, 0.35));
    EXPECT_EQ(expectAnalyticHits(withMethod(RaymarchingMethod::SPHERE_TRACING)),
        expectAnalyticHits(withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING, 0)));
}

/** The ray leaves a side of the torus by the shortest way, so its step goes to the end, over the other side */
TEST_F(PlanarSphereTracingTest, given_stepUpToTheEndOfTheRay_when_itJumpsASurface_then_itIsFound)
{
    // 1. Arrange
    addBody(new Torus(1, 0.05));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withMethod(RaymarchingMethod::PLANAR_SPHERE_TRACING));
    const Ray ray(Vector3Dd(-0.7, 0, 0), Vector3Dd(1, 0, 0));

    // Action / Assert: the other side is between 1.65 and 1.75
    EXPECT_EQ(1, marcher.transmittance(ray, VSDK::EPSILON, 1.6, &scratch, &workspace, false));
    for ( int i = 0; i < 20; i++ ) {
        EXPECT_EQ(0, marcher.transmittance(ray, VSDK::EPSILON, 1.7 + 0.1 * i, &scratch, &workspace, false)) << i;
    }
}
