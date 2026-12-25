#include <cmath>
#include <cstdlib>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

/** Compares images and depth buffers of a scene with those of the CPU */
class VulkanSimpleRaytracerTest : public ::testing::Test {
  protected:
    static const int WIDTH = 240;
    static const int HEIGHT = 180;

    SimpleScene scene;
    RendererConfiguration configuration;
    RGBImageUncompressed image;
    RGBImageUncompressed expectedImage;
    ZBuffer depth;
    ZBuffer expectedDepth;

    VulkanSimpleRaytracerTest() : depth(WIDTH, HEIGHT), expectedDepth(WIDTH, HEIGHT)
    {
    }

    /** @return null without a device; never deleted, as in VulkanGeometryQueries */
    static VulkanSession *
    getSession()
    {
        static VulkanSession *session = nullptr;
        if (session == nullptr) {
            session = new VulkanSession();
            session->getSpirvReader().addSearchPath("build/etc/spir-v");
            session->init(true);
        }
        return session->isInitialized() ? session : nullptr;
    }

    SimpleSceneSnapshot *
    load(const char *name)
    {
        const java::String path = java::String("../../etc/geometry/mitscenes/") + name;
        ReaderMitScene reader;
        reader.importEnvironment(path.c_str(), &scene);
        image.init(WIDTH, HEIGHT);
        expectedImage.init(WIDTH, HEIGHT);
        return scene.exportToSimpleSceneSnapshot(
            scene.getActiveCamera()->exportToCameraSnapshot(WIDTH, HEIGHT),
            scene.getActiveBackground());
    }

    void
    renderInCpu(SimpleSceneSnapshot &snapshot)
    {
        SimpleRaytracer::prepareAccelerationStructures(snapshot.getSimpleBodies(), &configuration);
        ParallelRaytracer raytracer;
        raytracer.execute(&expectedImage, &expectedDepth, DepthBufferMode::OPENGL_DEPTH,
            &configuration, &snapshot, false);
        raytracer.dispose();
    }

    /** Fraction of the pixels with another color, by more than 8 of 255 */
    double
    getColorDifference()
    {
        int count = 0;
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                RGBPixel a;
                RGBPixel b;
                image.getPixelRgb(x, y, &a);
                expectedImage.getPixelRgb(x, y, &b);
                const int red = static_cast<unsigned char>(a.getR()) - static_cast<unsigned char>(b.getR());
                const int green = static_cast<unsigned char>(a.getG()) - static_cast<unsigned char>(b.getG());
                const int blue = static_cast<unsigned char>(a.getB()) - static_cast<unsigned char>(b.getB());
                count += std::abs(red) > 8 || std::abs(green) > 8 || std::abs(blue) > 8 ? 1 : 0;
            }
        }
        return count / static_cast<double>(WIDTH * HEIGHT);
    }

    double
    getDepthDifference() const
    {
        int count = 0;
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                count += std::fabs(depth.getDepth(x, y) - expectedDepth.getDepth(x, y)) > 1.0e-4 ? 1 : 0;
            }
        }
        return count / static_cast<double>(WIDTH * HEIGHT);
    }

    void
    check(const char *name, bool isHardware, bool isDoublePrecision)
    {
        VulkanSession *session = getSession();
        if (session == nullptr || (isHardware && !session->isRayTracingEnabled())) {
            GTEST_SKIP() << "No Vulkan 1.4 device for this method";
        }
        SimpleSceneSnapshot *snapshot = load(name);
        renderInCpu(*snapshot);

        VulkanSimpleRaytracer raytracer(*session);
        raytracer.setHardwareRayTracing(isHardware);
        raytracer.setDoublePrecision(isDoublePrecision);
        ASSERT_TRUE(raytracer.setScene(*snapshot, configuration));
        ASSERT_TRUE(raytracer.execute(
            *snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));

        EXPECT_LE(getColorDifference(), isDoublePrecision ? 0.0 : 5.0e-4);
        EXPECT_LE(getDepthDifference(), isDoublePrecision ? 0.0 : 5.0e-4);
        delete snapshot;
    }
};

TEST_F(VulkanSimpleRaytracerTest, ComputeRendersAsTheCpu)
{
    check("balls_torus.ray", false, false);
}

TEST_F(VulkanSimpleRaytracerTest, ComputeInDoublePrecisionRendersAsTheCpu)
{
    check("quadric_ellipsoid.ray", false, true);
}

TEST_F(VulkanSimpleRaytracerTest, HardwareRendersAsTheCpu)
{
    check("balls_torus.ray", true, false);
}

TEST_F(VulkanSimpleRaytracerTest, HardwareRendersConstructiveSolidsAsTheCpu)
{
    check("csg_lens.ray", true, false);
}

TEST_F(VulkanSimpleRaytracerTest, PolygonsOfTheSolidsStayCloseToThem)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    SimpleSceneSnapshot *snapshot = load("csg_lens.ray");
    renderInCpu(*snapshot);
    configuration.setUsePolygonalApproximationOnGpu(true);
    VulkanSimpleRaytracer raytracer(*session);
    raytracer.setHardwareRayTracing(false);
    ASSERT_TRUE(raytracer.setScene(*snapshot, configuration));
    ASSERT_TRUE(raytracer.execute(*snapshot->getCameraSnapshot(), image));
    // The constructive solids keep their surfaces
    EXPECT_LE(getColorDifference(), 0.02);
    delete snapshot;
}
