#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"

static const double ALPHA = 1e-4;

static void addBody(SimpleScene* scene, Geometry* geometry, const Vector3Dd& position, const Vector3Dd& scale)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    body->setScale(scale);
    scene->addBody(body);
}

static RaymarchingConfiguration withClarity(double proportion, double exponent)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::UNBOUNDING_SPHERES);
    configuration.setClarityProportion(proportion);
    configuration.setClarityExponent(exponent);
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
};

TEST(UnboundingSpheresTest, given_randomRays_when_marching_then_noHitIsMissedAndErrorIsTheTolerance)
{
    // 1. Arrange
    const Vector3Dd one(1, 1, 1);
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0), one);
    addBody(&scene, new Sphere(1.0), Vector3Dd(1.2, 0.3, 0), Vector3Dd(0.4, 0.8, 0.6));
    addBody(&scene, new PlanarHalfSpace(0.1, 0, 1, 1), Vector3Dd(0, 0, 0), one);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withClarity(ALPHA, 1));
    Query query;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    java::Random random(11);
    int hits = 0;
    int haloHits = 0;

    // Action
    for ( int i = 0; i < 4000; i++ ) {
        const Vector3Dd origin(4 * random.nextDouble() - 2, 4 * random.nextDouble() - 2, 4);
        const Vector3Dd target(6 * random.nextDouble() - 3, 6 * random.nextDouble() - 3, 3 * random.nextDouble());
        const Ray ray(origin, target.subtract(origin));
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &query.scratch, &query.workspace);
        const bool found = query.closestHit(marcher, ray);

        // Assert
        if ( expected && analytic.getHitDistance() < 1e4 ) {
            ASSERT_TRUE(found);
            hits++;
            EXPECT_LE(query.hit.getHitDistance(), analytic.getHitDistance() * (1 + 1e-9));
        }
        if ( found ) {
            const double t = query.hit.getHitDistance();
            const double distance = scene.getSimpleBodies().get(query.hit.getInstanceIndex())->signedDistance(
                ray.getOrigin().add(ray.getDirection().multiply(t)));
            EXPECT_LE(java::Math::abs(distance), ALPHA * t);
            haloHits += expected ? 0 : 1;
        }
    }
    EXPECT_GT(hits, 2000);
    EXPECT_LT(haloHits, 20); // Only rays closer to a surface than the tolerance
    EXPECT_EQ(0, query.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
}

TEST(UnboundingSpheresTest, given_rayFromInside_when_marching_then_hitIsTheExit)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withClarity(1e-6, 0));
    Query query;

    // Action
    const bool found = query.closestHit(marcher, Ray(Vector3Dd(0.5, 0, 0), Vector3Dd(1, 0, 0)));

    // Assert
    EXPECT_TRUE(found);
    EXPECT_NEAR(0.5, query.hit.getHitDistance(), 1e-6);
}

TEST(UnboundingSpheresTest, given_rayThatStartsOnASurface_when_marching_then_itLeavesIt)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 5), Vector3Dd(1, 1, 1));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withClarity(1e-3, 0));
    Query query;

    // Action
    const bool found = query.closestHit(marcher, Ray(Vector3Dd(0, 0, 1.0001), Vector3Dd(0, 0, 1)));

    // Assert
    EXPECT_TRUE(found);
    EXPECT_EQ(1, query.hit.getInstanceIndex());
    EXPECT_NEAR(3 - 0.0001, query.hit.getHitDistance(), 1e-3);
}

TEST(UnboundingSpheresTest, given_halfSpace_when_marching_then_onlyParallelRaysReachTheLimit)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withClarity(ALPHA, 0));
    Query query;
    const RaymarchingStatistics& statistics = query.workspace.getRaymarchingStatistics();

    // Action
    const bool away = query.closestHit(marcher, Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 1)));
    const long long stepsAway = statistics.getSteps();
    const long long limitAway = statistics.getRaysAtStepLimit();
    const bool parallel = query.closestHit(marcher, Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 0)));

    // Assert
    EXPECT_FALSE(away);
    EXPECT_LT(stepsAway, 40); // The distance grows with the ray, and so do the steps
    EXPECT_EQ(0, limitAway);
    EXPECT_FALSE(parallel);
    EXPECT_EQ(1, statistics.getRaysAtStepLimit());
}

TEST(UnboundingSpheresTest, given_clarityExponent_when_marching_then_toleranceFollowsTheDistance)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const Ray ray(Vector3Dd(0, 0, 10), Vector3Dd(0, 3, -4)); // Reaches the plane at 12.5
    Query query;
    double gaps[3];

    // Action
    for ( int exponent = 0; exponent < 3; exponent++ ) {
        const RaymarchingIntersector marcher(prepared, withClarity(1e-3, exponent));
        ASSERT_TRUE(query.closestHit(marcher, ray));
        gaps[exponent] = (12.5 - query.hit.getHitDistance()) * 0.8; // Distance to the plane at the hit
    }

    // Assert
    EXPECT_LE(gaps[0], 1e-3);
    EXPECT_LE(gaps[1], 12.5e-3);
    EXPECT_GT(gaps[1], 1e-3);
    EXPECT_LE(gaps[2], 156.25e-3);
    EXPECT_GT(gaps[2], 12.5e-3);
}

TEST(UnboundingSpheresTest, given_camera_when_configuring_then_clarityIsATenthOfItsPixel)
{
    // 1. Arrange
    Camera perspective;
    Camera orthogonal;
    perspective.setFov(90);
    orthogonal.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    orthogonal.setOrthogonalZoom(0.5);
    CameraSnapshot* perspectiveSnapshot = perspective.exportToCameraSnapshot(200, 200);
    CameraSnapshot* orthogonalSnapshot = orthogonal.exportToCameraSnapshot(200, 200);

    // Action
    const RaymarchingConfiguration a = SimpleRaymarcher::forCamera(RaymarchingConfiguration(), *perspectiveSnapshot);
    const RaymarchingConfiguration b = SimpleRaymarcher::forCamera(RaymarchingConfiguration(), *orthogonalSnapshot);
    const RaymarchingConfiguration c = SimpleRaymarcher::forCamera(withClarity(0.5, 2), *orthogonalSnapshot);

    // Assert
    EXPECT_NEAR(0.1 * 2.0 / 200, a.getClarityProportion(), 1e-6); // A view plane 2 wide at distance 1
    EXPECT_DOUBLE_EQ(1, a.getClarityExponent());
    EXPECT_GT(b.getClarityProportion(), 0);
    EXPECT_DOUBLE_EQ(0, b.getClarityExponent());
    EXPECT_DOUBLE_EQ(0.5, c.getClarityProportion());
    EXPECT_DOUBLE_EQ(2, c.getClarityExponent());
    delete perspectiveSnapshot;
    delete orthogonalSnapshot;
}
