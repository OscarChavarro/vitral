#include <cmath>
#include <cstdio>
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

    /** @param name of `etc/geometry/mitscenes`, or an absolute path */
    SimpleSceneSnapshot *
    load(const char *name)
    {
        const java::String path =
            name[0] == '/' ? java::String(name) : java::String("../../etc/geometry/mitscenes/") + name;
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

TEST_F(VulkanSimpleRaytracerTest, SphereMapsAreSeenAsInTheCpu)
{
    check("spheremap.ray", false, true);
}

TEST_F(VulkanSimpleRaytracerTest, HardwareRendersConstructiveSolidsAsTheCpu)
{
    check("csg_lens.ray", true, false);
}

/** `csg_lens.ray` with a ball of 45 bites, and its shadow */
class VulkanLargeSolidTest : public VulkanSimpleRaytracerTest {
  protected:
    char path[32] = "/tmp/vulkanLargeSolidXXXXXX";

    void SetUp() override
    {
        const int descriptor = mkstemp(path);
        ASSERT_GE(descriptor, 0);
        FILE *file = fdopen(descriptor, "w");
        fprintf(file, "viewport 640 480\neye 3 -6 3\nup 0 0 1\nlookat 0 0 0.6\nfov 45\n"
            "background 0.08 0.12 0.2\nsurface 0.7 0.72 0.75 0.2 0.8 0.2 20 0 0 1\nhalfspace 0 0 1 0\n"
            "surface 0.9 0.8 0.3 0.2 0.8 0.7 60 0.1 0 1\ncsg difference\nsphere 0 0 1.5 1.3\n");
        for (int i = 0; i < 45; i++) {
            const double z = 1.0 - 2.0 * (i + 0.5) / 45;
            const double radius = std::sqrt(1.0 - z * z);
            fprintf(file, "sphere %.6f %.6f %.6f 0.3\n", 1.3 * radius * std::cos(2.399963 * i),
                1.3 * radius * std::sin(2.399963 * i), 1.5 + 1.3 * z);
        }
        fprintf(file, "end\nlight 0.35 0.35 0.35 ambient\nlight 0.9 0.9 0.9 point 4 -3 6\n");
        fclose(file);
    }

    void TearDown() override
    {
        remove(path);
    }
};

TEST_F(VulkanLargeSolidTest, ComputeRendersAsTheCpu)
{
    check(path, false, false);
}

TEST_F(VulkanLargeSolidTest, HardwareRendersAsTheCpu)
{
    check(path, true, false);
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
