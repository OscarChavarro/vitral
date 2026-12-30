#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#ifdef VITRAL_WITH_POSIX_THREADS
#include <unistd.h>
#endif
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

// Turbo C++ counterpart of
// cpp/base/src/test/vsdk/toolkit/render/raytracing/ParallelRaytracerTest.cpp
// (Java's `vsdk.toolkit.render.raytracing.ParallelRaytracerTest`)

static SimpleBody* createBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    SimpleMaterial material;

    body->setGeometry(geometry);
    body->setPosition(position);
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(material.withDiffuse(ColorRgb(0.8, 0.5, 0.3))));
    return body;
}

static void fillScene(SimpleScene* scene)
{
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();

    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        Math::toRadians(45), Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene->addCamera(camera);
    scene->addBackground(background);
    scene->addBody(createBody(new Sphere(1.0), Vector3Dd(0, 0, 0)));
    scene->addBody(createBody(new Box(1, 2, 1), Vector3Dd(1.5, 0, 0)));
    scene->addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
}

static BOOLEAN samePixel(const RGBPixel& a, const RGBPixel& b)
{
    return a.getR() == b.getR() && a.getG() == b.getG() && a.getB() == b.getB();
}

TEST(ParallelRaytracerTest, given_scene_when_raytracingInParallel_then_imageEqualsSerialRaytracing) {
    // 1. Arrange
    int x;
    int y;
    int width = 97;
    int height = 61;
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed serialImage;
    RGBImageUncompressed parallelImage;
    ParallelRaytracer parallelRaytracer(4);
    serialImage.init(width, height);
    parallelImage.init(width, height);

    // Action
    SimpleRaytracer serialRaytracer;
    serialRaytracer.execute(&serialImage, &quality, snapshot, 0, 0);
    parallelRaytracer.execute(&parallelImage, &quality, snapshot, FALSE);
    // Threads are reused between images
    parallelRaytracer.execute(&parallelImage, &quality, snapshot, FALSE);
    parallelRaytracer.dispose();

    // Assert
    int differentPixels = 0;
    int objectPixels = 0;
    RGBPixel backgroundPixel;
    RGBPixel expected;
    RGBPixel actual;
    serialImage.getPixelRgb(0, 0, &backgroundPixel);
    for ( y = 0; y < height; y++ ) {
        for ( x = 0; x < width; x++ ) {
            serialImage.getPixelRgb(x, y, &expected);
            parallelImage.getPixelRgb(x, y, &actual);
            if ( !samePixel(expected, actual) ) {
                differentPixels++;
            }
            if ( !samePixel(expected, backgroundPixel) ) {
                objectPixels++;
            }
        }
    }
    EXPECT_GT(objectPixels, 100);
    EXPECT_EQ(differentPixels, 0);

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_defaultConstructor_when_created_then_usesOneThreadPerProcessor) {
    // Action
    ParallelRaytracer raytracer;

    // Assert
#ifdef VITRAL_WITH_POSIX_THREADS
    EXPECT_EQ(raytracer.getNumberOfThreads(), (int)sysconf(_SC_NPROCESSORS_ONLN));
#else
    EXPECT_EQ(raytracer.getNumberOfThreads(), 1);
#endif
}

TEST(ParallelRaytracerTest, given_scene_when_raytracingInParallel_then_rayStatisticsEqualSerial) {
    // 1. Arrange
    int width = 97;
    int height = 61;
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    ParallelRaytracer parallelRaytracer(4);
    image.init(width, height);

    // Action
    SimpleRaytracer serialRaytracer;
    serialRaytracer.execute(&image, &quality, snapshot, 0, 0);
    parallelRaytracer.execute(&image, &quality, snapshot, FALSE);
    // Each call reports its own rays, not the sum of the calls
    parallelRaytracer.execute(&image, &quality, snapshot, FALSE);
    parallelRaytracer.dispose();

    // Assert
    // Diffuse bodies spawn no secondary rays, so there is one
    // nearest-hit ray per pixel, plus shadow rays from the lit points
    const RenderRayStatistics& serial = serialRaytracer.getRayStatistics();
    const RenderRayStatistics& parallel = parallelRaytracer.getRayStatistics();
    EXPECT_EQ(serial.getRays(), (long long)width * height);
    EXPECT_GT(serial.getShadowRays(), 0);
    EXPECT_EQ(serial.getReflectedRays(), 0);
    EXPECT_EQ(serial.getRefractedRays(), 0);
    EXPECT_EQ(serial.getTransmittedRays(), 0);
    EXPECT_EQ(parallel.getRays(), serial.getRays());
    EXPECT_EQ(parallel.getShadowRays(), serial.getShadowRays());
    EXPECT_EQ(parallel.getReflectedRays(), serial.getReflectedRays());
    EXPECT_EQ(parallel.getRefractedRays(), serial.getRefractedRays());
    EXPECT_EQ(parallel.getTransmittedRays(), serial.getTransmittedRays());

    // Action
    serialRaytracer.clearRayStatistics();

    // Assert
    EXPECT_EQ(serialRaytracer.getRayStatistics().getRays(), 0);

    delete snapshot;
}

VITRAL_TEST_MAIN()
