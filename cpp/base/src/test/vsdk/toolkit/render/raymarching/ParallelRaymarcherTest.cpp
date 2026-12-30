#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raymarching/ParallelRaymarcher.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

static const int WIDTH = 96;
static const int HEIGHT = 71;

static void addBody(SimpleScene* scene, Geometry* geometry, const Vector3Dd& position)
{
    SimpleMaterial material;
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    body->setMaterial(new SimpleMaterial(material.withDiffuse(ColorRgb(0.6, 0.4, 0.3)).withReflectionCoefficient(0.5)));
    scene->addBody(body);
}

/** Image and depth of a renderer */
struct Picture {
    RGBImageUncompressed image;
    ZBuffer depth;
    Picture() : depth(WIDTH, HEIGHT) { image.init(WIDTH, HEIGHT); }

    int differencesWith(Picture& other)
    {
        int differences = 0;
        RGBPixel p;
        RGBPixel q;
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                image.getPixelRgb(x, y, &p);
                other.image.getPixelRgb(x, y, &q);
                if ( p.getR() != q.getR() || p.getG() != q.getG() || p.getB() != q.getB() ||
                     depth.getDepth(x, y) != other.depth.getDepth(x, y) ) {
                    differences++;
                }
            }
        }
        return differences;
    }
};

class ParallelRaymarcherTest : public ::testing::Test {
  protected:
    SimpleScene scene;
    SimpleSceneSnapshot* snapshot;
    RendererConfiguration quality;

    void SetUp() override
    {
        addBody(&scene, new Sphere(1.0), Vector3Dd(0, 0, 0));
        addBody(&scene, new Sphere(0.5), Vector3Dd(1.2, -1.2, 0));
        addBody(&scene, new PlanarHalfSpace(0, 0, 1, 1), Vector3Dd(0, 0, 0));
        Camera* camera = new Camera();
        SimpleBackground* background = new SimpleBackground();
        camera->setPosition(Vector3Dd(-5, -5, 5));
        camera->setRotation(Matrix4x4d().eulerAnglesRotation(
            java::Math::toRadians(45), java::Math::toRadians(-15), 0));
        background->setColor(0.2, 0.3, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
        snapshot = scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    }

    void TearDown() override { delete snapshot; }
};

TEST_F(ParallelRaymarcherTest, given_methodsAndThreads_when_marching_then_imageDepthAndWorkEqualTheSerialOnes)
{
    // 1. Arrange
    const int threads[4] = {1, 2, 7, 72};
    for ( int method = 0; method < RaymarchingMethodUtil::COUNT; method++ ) {
        RaymarchingConfiguration configuration;
        configuration.setMethod(static_cast<RaymarchingMethod>(method));
        configuration.setMaximumSteps(500);
        SimpleRaymarcher serial(configuration);
        Picture expected;
        serial.execute(&expected.image, &quality, snapshot, 0, &expected.depth, DepthBufferMode::RAY_DISTANCE);
        const RaymarchingStatistics& expectedWork = serial.getMarchingStatistics();

        for ( int i = 0; i < 4; i++ ) {
            // Action
            ParallelRaymarcher parallel(threads[i]);
            Picture actual;
            parallel.setConfiguration(configuration);
            parallel.execute(&actual.image, &quality, snapshot, false, &actual.depth, DepthBufferMode::RAY_DISTANCE);

            // Assert
            const RaymarchingStatistics& work = parallel.getMarchingStatistics();
            EXPECT_EQ(0, expected.differencesWith(actual)) << "method " << method << " threads " << threads[i];
            EXPECT_EQ(parallel.getRayStatistics().getRays() + parallel.getRayStatistics().getShadowRays(), work.getRays());
            EXPECT_EQ(expectedWork.getSteps(), work.getSteps());
            EXPECT_EQ(expectedWork.getDistanceEvaluations(), work.getDistanceEvaluations());
            EXPECT_EQ(expectedWork.getRaysAtStepLimit(), work.getRaysAtStepLimit());
            EXPECT_GT(parallel.getRayStatistics().getShadowRays(), 0);
            EXPECT_GT(parallel.getRayStatistics().getReflectedRays(), 0);
            EXPECT_EQ(0, parallel.getRayStatistics().getRefractedRays());
        }
    }
}

TEST_F(ParallelRaymarcherTest, given_raymarcher_when_usedAgainAndDisposed_then_theImageIsTheSame)
{
    // 1. Arrange
    ParallelRaymarcher raymarcher(5);
    Picture first;
    Picture second;
    Picture third;

    // Action
    raymarcher.execute(&first.image, &quality, snapshot, false, &first.depth, DepthBufferMode::RAY_DISTANCE);
    const long long steps = raymarcher.getMarchingStatistics().getSteps();
    raymarcher.execute(&second.image, &quality, snapshot, false, &second.depth, DepthBufferMode::RAY_DISTANCE);
    raymarcher.dispose();
    raymarcher.execute(&third.image, &quality, snapshot, false, &third.depth, DepthBufferMode::RAY_DISTANCE);

    // Assert
    EXPECT_EQ(0, first.differencesWith(second));
    EXPECT_EQ(0, first.differencesWith(third));
    EXPECT_GT(steps, 0);
    EXPECT_EQ(steps, raymarcher.getMarchingStatistics().getSteps()); // Of the last image, not added
}

TEST_F(ParallelRaymarcherTest, given_effectSwitches_when_raytracingInParallel_then_theyAreThoseOfTheSerialOne)
{
    for ( int enabled = 0; enabled < 2; enabled++ ) {
        // 1. Arrange
        SimpleRaytracer serial;
        ParallelRaytracer parallel(4);
        Picture expected;
        Picture actual;
        serial.setShadowsEnabled(enabled != 0);
        serial.setReflectionEnabled(enabled != 0);
        serial.setRefractionEnabled(enabled != 0);
        parallel.setShadowsEnabled(enabled != 0);
        parallel.setReflectionEnabled(enabled != 0);
        parallel.setRefractionEnabled(enabled != 0);

        // Action
        serial.execute(&expected.image, &quality, snapshot, 0, &expected.depth, DepthBufferMode::RAY_DISTANCE, 0, 0,
            WIDTH, HEIGHT);
        parallel.execute(&actual.image, &actual.depth, DepthBufferMode::RAY_DISTANCE, &quality, snapshot, false);

        // Assert
        EXPECT_EQ(0, expected.differencesWith(actual));
        EXPECT_EQ(enabled != 0, parallel.getRayStatistics().getShadowRays() > 0);
        EXPECT_EQ(enabled != 0, parallel.getRayStatistics().getReflectedRays() > 0);
        EXPECT_EQ(0, parallel.getMarchingStatistics().getSteps());
    }
}
