#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

static const int WIDTH = 80;
static const int HEIGHT = 60;

static void addBody(SimpleScene* scene, Geometry* geometry, const Vector3Dd& position)
{
    SimpleMaterial material;
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    body->setMaterial(new SimpleMaterial(material.withDiffuse(ColorRgb(0.6, 0.4, 0.3))));
    scene->addBody(body);
}

static SimpleSceneSnapshot* createSnapshot(SimpleScene* scene)
{
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene->addCamera(camera);
    scene->addBackground(background);
    scene->addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
    return scene->exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
}

static int largestDifference(RGBImageUncompressed& a, RGBImageUncompressed& b, int x, int y)
{
    RGBPixel p;
    RGBPixel q;
    a.getPixelRgb(x, y, &p);
    b.getPixelRgb(x, y, &q);
    const int r = java::Math::abs((int)(unsigned char)p.getR() - (int)(unsigned char)q.getR());
    const int g = java::Math::abs((int)(unsigned char)p.getG() - (int)(unsigned char)q.getG());
    const int bl = java::Math::abs((int)(unsigned char)p.getB() - (int)(unsigned char)q.getB());
    return java::Math::max(r, java::Math::max(g, bl));
}

static RaymarchingConfiguration withStep(double step, int maximumSteps = 100000)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::FIXED_STEP);
    configuration.setStepSize(step);
    configuration.setMaximumSteps(maximumSteps);
    return configuration;
}

TEST(RaymarchingIntersectorTest, given_randomRays_when_marching_then_hitIsWithinAStepAfterTheAnalyticOne)
{
    // 1. Arrange
    const double step = 0.05;
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0));
    addBody(&scene, new Sphere(0.6), Vector3Dd(1.2, 0.3, 0));
    addBody(&scene, new Sphere(0.4), Vector3Dd(-1.5, 0.3, 0.8));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withStep(step));
    RayQueryWorkspace workspace;
    RayHit scratch(RayHit::DETAIL_NONE, false);
    java::Random random(5);
    int hits = 0;
    int missed = 0;

    // Action
    for ( int i = 0; i < 4000; i++ ) {
        const Vector3Dd origin(4 * random.nextDouble() - 2, 4 * random.nextDouble() - 2, 4);
        const Vector3Dd target(4 * random.nextDouble() - 2, 2 * random.nextDouble() - 1, 0);
        const Ray ray(origin, target.subtract(origin));
        RayHit analytic(RayHit::DETAIL_NONE, false);
        RayHit marched(RayHit::DETAIL_NONE, false);
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &scratch, &workspace);
        const bool found = marcher.closestHit(ray, VSDK::EPSILON, &marched, &scratch, &workspace);

        // Assert
        EXPECT_TRUE(expected || !found);
        if ( expected && !found ) {
            missed++;
        }
        if ( found ) {
            hits++;
            EXPECT_GE(marched.getHitDistance(), analytic.getHitDistance() - 1e-9);
            if ( marched.getInstanceIndex() == analytic.getInstanceIndex() ) {
                EXPECT_LE(marched.getHitDistance(), analytic.getHitDistance() + step + 1e-9);
            }
        }
    }
    EXPECT_GT(hits, 1000);
    EXPECT_LT(missed, hits / 50); // Only where the chord is shorter than a step
}

TEST(RaymarchingIntersectorTest, given_rayFromInside_when_marching_then_hitIsTheExit)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0));
    addBody(&scene, new PlanarHalfSpace(0, 0, 1, -3), Vector3Dd(0, 0, 0)); // z <= 3
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withStep(0.125));
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);

    // Action
    const bool sphereFound = marcher.closestHit(Ray(Vector3Dd(), Vector3Dd(0, 0, 1)), VSDK::EPSILON, &hit, &scratch,
        &workspace);
    const double sphereExit = hit.getHitDistance();
    const int sphereBody = hit.getInstanceIndex();
    const bool planeFound = marcher.closestHit(Ray(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, 1)), VSDK::EPSILON, &hit,
        &scratch, &workspace);

    // Assert
    EXPECT_TRUE(sphereFound);
    EXPECT_EQ(0, sphereBody);
    EXPECT_DOUBLE_EQ(1.0, sphereExit);
    EXPECT_TRUE(planeFound);
    EXPECT_EQ(1, hit.getInstanceIndex());
    EXPECT_DOUBLE_EQ(1.0, hit.getHitDistance());
}

TEST(RaymarchingIntersectorTest, given_stepLimit_when_marching_then_rayIsAbandonedAndCounted)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withStep(0.5, 10));
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);

    // Action
    const bool away = marcher.closestHit(Ray(Vector3Dd(0, 0, 1.2), Vector3Dd(0, 0, 1)), VSDK::EPSILON, &hit, &scratch,
        &workspace);
    const bool towards = marcher.closestHit(Ray(Vector3Dd(0, 0, 1.2), Vector3Dd(0, 0, -1)), VSDK::EPSILON, &hit,
        &scratch, &workspace);

    // Assert
    const RaymarchingStatistics& statistics = workspace.getRaymarchingStatistics();
    EXPECT_FALSE(away);
    EXPECT_TRUE(towards);
    EXPECT_DOUBLE_EQ(1.5, hit.getHitDistance());
    EXPECT_EQ(2, statistics.getRays());
    EXPECT_EQ(10 + 3, statistics.getSteps());
    EXPECT_EQ(10 + 3 + 2, statistics.getDistanceEvaluations()); // One more per ray: the side where it starts
    EXPECT_EQ(1, statistics.getRaysAtStepLimit());
}

TEST(RaymarchingIntersectorTest, given_automaticStep_when_created_then_itDependsOnTheSmallestBody)
{
    // 1. Arrange
    SimpleScene finite;
    SimpleScene unbounded;
    addBody(&finite, new Sphere(1.0), Vector3Dd(0, 0, 0));
    addBody(&finite, new Sphere(0.25), Vector3Dd(3, 0, 0));
    addBody(&unbounded, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0));
    addBody(&unbounded, new Sphere(1000), Vector3Dd(0, 0, 0)); // Its steps are too long for the other one
    const PreparedSimpleScene preparedFinite(finite.getSimpleBodies());
    const PreparedSimpleScene preparedUnbounded(unbounded.getSimpleBodies());

    // Action
    const RaymarchingIntersector finiteMarcher(preparedFinite, RaymarchingConfiguration());
    const RaymarchingIntersector unboundedMarcher(preparedUnbounded, RaymarchingConfiguration());

    // Assert
    EXPECT_NEAR(0.5 / RaymarchingIntersector::STEPS_IN_SMALLEST_BODY, finiteMarcher.getStepSize(), 1e-9);
    EXPECT_DOUBLE_EQ(1.0 / RaymarchingIntersector::STEPS_IN_SMALLEST_BODY, unboundedMarcher.getStepSize());
}

TEST(SimpleRaymarcherTest, given_scene_when_marching_then_imageIsCloseToTheRaytracedOne)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0));
    addBody(&scene, new Sphere(0.5), Vector3Dd(1.2, -1.2, 0));
    addBody(&scene, new PlanarHalfSpace(0, 0, 1, 1), Vector3Dd(0, 0, 0));
    SimpleSceneSnapshot* snapshot = createSnapshot(&scene);
    RendererConfiguration quality;
    RGBImageUncompressed expected;
    RGBImageUncompressed actual;
    ZBuffer expectedDepth(WIDTH, HEIGHT);
    ZBuffer actualDepth(WIDTH, HEIGHT);
    expected.init(WIDTH, HEIGHT);
    actual.init(WIDTH, HEIGHT);
    SimpleRaytracer raytracer;
    raytracer.setShadowsEnabled(false);
    raytracer.setReflectionEnabled(false);
    raytracer.setRefractionEnabled(false);
    const double step = 0.002;
    SimpleRaymarcher raymarcher(withStep(step));
    raymarcher.setShadowsEnabled(false);
    raymarcher.setReflectionEnabled(false);

    // Action
    raytracer.execute(&expected, &quality, snapshot, 0, &expectedDepth, DepthBufferMode::RAY_DISTANCE, 0, 0, WIDTH,
        HEIGHT);
    raymarcher.execute(&actual, &quality, snapshot, 0, &actualDepth, DepthBufferMode::RAY_DISTANCE);

    // Assert
    int different = 0;
    int objectPixels = 0;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            if ( largestDifference(expected, actual, x, y) > 2 ) {
                different++;
            }
            const double a = expectedDepth.getDepth(x, y);
            const double b = actualDepth.getDepth(x, y);
            if ( a < 100 && java::Math::abs(a - b) <= step + 1e-5 ) {
                objectPixels++;
            }
        }
    }
    EXPECT_LT(different, WIDTH * HEIGHT / 100);
    EXPECT_GT(objectPixels, WIDTH * HEIGHT / 2);
    EXPECT_EQ((long long)WIDTH * HEIGHT, raymarcher.getMarchingStatistics().getRays());
    EXPECT_EQ(0, raymarcher.getRayStatistics().getShadowRays());
    delete snapshot;
}

TEST(SimpleRaymarcherTest, given_bodyWithoutDistance_when_marching_then_itIsNotDrawn)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(&scene, new Cone(1, 1, 2, true, false, false), Vector3Dd(0, 0, 0));
    SimpleSceneSnapshot* snapshot = createSnapshot(&scene);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    SimpleRaymarcher raymarcher;
    RGBPixel pixel;
    int others = 0;

    // Action
    raymarcher.execute(&image, &quality, snapshot, 0);

    // Assert
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            image.getPixelRgb(x, y, &pixel);
            if ( pixel.getR() != (char)51 || pixel.getG() != (char)76 || pixel.getB() != (char)102 ) {
                others++;
            }
        }
    }
    EXPECT_FALSE(RaymarchingIntersector::canMarch(*scene.getSimpleBodies().get(0)));
    EXPECT_EQ(0, others);
    EXPECT_EQ(0, raymarcher.getMarchingStatistics().getSteps());
    delete snapshot;
}
