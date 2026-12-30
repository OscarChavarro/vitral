#include <gtest/gtest.h>
#include <unistd.h>
#include "java/lang/IllegalArgumentException.h"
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
#include <string>
#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"

// C++ counterpart of Java's `vsdk.toolkit.render.ParallelRaytracerTest`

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
        java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene->addCamera(camera);
    scene->addBackground(background);
    scene->addBody(createBody(new Sphere(1.0), Vector3Dd(0, 0, 0)));
    scene->addBody(createBody(new Box(1, 2, 1), Vector3Dd(1.5, 0, 0)));
    scene->addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
}

static bool samePixel(const RGBPixel& a, const RGBPixel& b)
{
    return a.getR() == b.getR() && a.getG() == b.getG() && a.getB() == b.getB();
}

// A box that can not be intersected
class FailingBox : public Box {
  public:
    using Box::doIntersectionFirstHit;

    FailingBox() : Box(2, 2, 2) {}

    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override
    {
        (void)inRay;
        (void)outHit;
        throw java::IllegalStateException("Injected failure");
    }
};

TEST(ParallelRaytracerTest, given_scene_when_raytracingInParallel_then_imageEqualsSerialRaytracing) {
    // 1. Arrange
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

    SimpleRaytracer serialRaytracer;
    int differentPixels = 0;
    int objectPixels = 0;
    RGBPixel backgroundPixel;
    RGBPixel expected;
    RGBPixel actual;

    // Action
    serialRaytracer.execute(&serialImage, &quality, snapshot, 0, 0);
    parallelRaytracer.execute(&parallelImage, &quality, snapshot, false);
    // Threads are reused between images
    parallelRaytracer.execute(&parallelImage, &quality, snapshot, false);
    parallelRaytracer.dispose();
    serialImage.getPixelRgb(0, 0, &backgroundPixel);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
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

    // Assert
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

    SimpleRaytracer serialRaytracer;

    // Action
    serialRaytracer.execute(&image, &quality, snapshot, 0, 0);
    parallelRaytracer.execute(&image, &quality, snapshot, false);
    // Each call reports its own rays, not the sum of the calls
    parallelRaytracer.execute(&image, &quality, snapshot, false);
    parallelRaytracer.dispose();
    const RenderRayStatistics& serial = serialRaytracer.getRayStatistics();
    const RenderRayStatistics& parallel = parallelRaytracer.getRayStatistics();

    // Assert
    // Diffuse bodies spawn no secondary rays, so there is one
    // nearest-hit ray per pixel, plus shadow rays from the lit points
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

TEST(ParallelRaytracerTest, given_wrongNumberOfThreads_when_created_then_isRejected) {
    // Action / Assert
    EXPECT_THROW(ParallelRaytracer(0), java::IllegalArgumentException);
}

TEST(ParallelRaytracerTest, given_depthBuffers_when_raytracing_then_ownAndGivenOnesAreTheSerialOne) {
    // 1. Arrange
    int width = 32;
    int height = 24;
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);
    ZBuffer serial(width, height);
    ZBuffer given(width, height);
    ZBuffer untouched(width, height);
    ZBuffer smaller(width, height - 1);
    SimpleRaytracer serialRaytracer;
    ParallelRaytracer raytracer(3);
    untouched.setDepth(5, 6, 0.75f);
    serialRaytracer.execute(&image, &quality, snapshot, 0, &serial, DepthBufferMode::RAY_DISTANCE, 0, 0,
        width, height);

    // Action
    raytracer.setDepthBufferMode(DepthBufferMode::RAY_DISTANCE);
    raytracer.execute(&image, &quality, snapshot, false);
    raytracer.execute(&image, &given, DepthBufferMode::RAY_DISTANCE, &quality, snapshot, false);
    raytracer.execute(&image, &untouched, DepthBufferMode::NONE, &quality, snapshot, false);

    // Assert
    EXPECT_EQ(DepthBufferMode::RAY_DISTANCE, raytracer.getDepthBufferMode());
    ASSERT_TRUE(raytracer.getDepthBuffer() != 0);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            EXPECT_EQ(serial.getDepth(x, y), raytracer.getDepthBuffer()->getDepth(x, y));
            EXPECT_EQ(serial.getDepth(x, y), given.getDepth(x, y));
        }
    }
    EXPECT_EQ(0.75f, untouched.getDepth(5, 6));
    EXPECT_THROW(raytracer.execute(&image, &smaller, DepthBufferMode::RAY_DISTANCE, &quality, snapshot, false),
        java::IllegalArgumentException);
    raytracer.setDepthBufferMode(DepthBufferMode::NONE);
    EXPECT_TRUE(raytracer.getDepthBuffer() == 0);

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_depthRange_when_raytracing_then_theBackgroundIsAtItsFarValue) {
    // 1. Arrange
    int width = 32;
    int height = 24;
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);
    ParallelRaytracer raytracer(3);

    // Action
    raytracer.setOpenGlDepthRange(0.25, 0.5);
    raytracer.setDepthBufferMode(DepthBufferMode::OPENGL_DEPTH);
    raytracer.execute(&image, &quality, snapshot, false);

    // Assert: the center of the image sees the bodies, its corner does not
    EXPECT_EQ(0.25, raytracer.getOpenGlDepthRangeNear());
    EXPECT_EQ(0.5, raytracer.getOpenGlDepthRangeFar());
    EXPECT_EQ(0.5f, raytracer.getDepthBuffer()->getDepth(0, 0));
    EXPECT_GT(raytracer.getDepthBuffer()->getDepth(width / 2, height / 2), 0.25f);
    EXPECT_LT(raytracer.getDepthBuffer()->getDepth(width / 2, height / 2), 0.5f);

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_reportOfProgress_when_raytracing_then_theImageIsTheSame) {
    // 1. Arrange
    int width = 32;
    int height = 24;
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed silent;
    RGBImageUncompressed reported;
    silent.init(width, height);
    reported.init(width, height);
    ParallelRaytracer raytracer(3);
    raytracer.execute(&silent, &quality, snapshot, false);

    // Action
    testing::internal::CaptureStdout();
    raytracer.execute(&reported, &quality, snapshot, true);
    const std::string output = testing::internal::GetCapturedStdout();

    // Assert
    EXPECT_NE(std::string::npos, output.find("Starting parallel raytracing with 3 threads."));
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            RGBPixel expected;
            RGBPixel actual;
            silent.getPixelRgb(x, y, &expected);
            reported.getPixelRgb(x, y, &actual);
            EXPECT_TRUE(samePixel(expected, actual)) << x << " " << y;
        }
    }

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_emptyImage_when_raytracing_then_thereAreNoRays) {
    // 1. Arrange
    SimpleScene scene;
    fillScene(&scene);
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(8, 8);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    ParallelRaytracer raytracer(2);

    // Action
    raytracer.execute(&image, &quality, snapshot, false);
    raytracer.execute(&image, 0, DepthBufferMode::NONE, &quality, snapshot, false);

    // Assert
    EXPECT_EQ(0, raytracer.getRayStatistics().getRays());

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_failingGeometry_when_raytracing_then_theCallFails) {
    // 1. Arrange
    SimpleScene scene;
    fillScene(&scene);
    scene.addBody(createBody(new FailingBox(), Vector3Dd(0, 0, 1.5)));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(16, 12);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(16, 12);
    ParallelRaytracer raytracer(2);

    // Action / Assert
    EXPECT_THROW(raytracer.execute(&image, &quality, snapshot, false), java::IllegalStateException);

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_perspectiveCamera_when_encodingDepths_then_theyAreThoseOfGlFrustum) {
    // 1. Arrange: near 1 and far 3, so ndc = 2 - 3/depth
    Camera camera;
    camera.setPosition(Vector3Dd(0, 0, 0));
    camera.setNearPlaneDistance(1);
    camera.setFarPlaneDistance(3);
    camera.updateVectors();
    CameraSnapshot* snapshot = camera.exportToCameraSnapshot();
    const DepthBufferEncoder encoder(DepthBufferMode::OPENGL_DEPTH, snapshot);
    const DepthBufferEncoder half(DepthBufferMode::OPENGL_DEPTH, snapshot, 0.5, 1.0);

    // Action / Assert
    EXPECT_EQ(DepthBufferMode::OPENGL_DEPTH, encoder.getMode());
    EXPECT_NEAR(0.0, encoder.eyeDepthToWindowDepth(1), 1e-12);
    EXPECT_NEAR(0.5, encoder.eyeDepthToWindowDepth(1.5), 1e-12);
    EXPECT_NEAR(1.0, encoder.eyeDepthToWindowDepth(3), 1e-12);
    EXPECT_NEAR(0.75, half.eyeDepthToWindowDepth(1.5), 1e-12);
    // Out of the planes and behind the eye they are clamped
    EXPECT_EQ(1.0, encoder.eyeDepthToWindowDepth(10));
    EXPECT_EQ(0.0, encoder.eyeDepthToWindowDepth(0.5));
    EXPECT_EQ(0.5, half.eyeDepthToWindowDepth(-2));
    // A ray of 60 degrees from the front travels the double of its depth
    const Vector3Dd front = snapshot->getFront();
    const Vector3Dd side = snapshot->getFront().crossProduct(Vector3Dd(0, 0, 1)).normalized();
    const Vector3Dd ray = front.multiply(0.5).add(side.multiply(0.5 * java::Math::sqrt(3.0)));
    EXPECT_NEAR(0.5, encoder.encode(Vector3Dd(0, 0, 0), ray, 3), 1e-6);

    delete snapshot;
}

TEST(ParallelRaytracerTest, given_wrongCamera_when_encoderCreated_then_isRejected) {
    // 1. Arrange
    Camera camera;
    camera.setNearPlaneDistance(3);
    camera.setFarPlaneDistance(3);
    CameraSnapshot* snapshot = camera.exportToCameraSnapshot();

    // Action / Assert: ray distances do not use the planes
    EXPECT_THROW(DepthBufferEncoder(DepthBufferMode::RAY_DISTANCE, 0), java::IllegalArgumentException);
    EXPECT_THROW(DepthBufferEncoder(DepthBufferMode::OPENGL_DEPTH, snapshot), java::IllegalArgumentException);
    EXPECT_EQ(7.0f, DepthBufferEncoder(DepthBufferMode::RAY_DISTANCE, snapshot).encode(
        Vector3Dd(1, 2, 3), Vector3Dd(1, 0, 0), 7));

    delete snapshot;
}
