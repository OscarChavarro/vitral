#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raymarching/ParallelRaymarcher.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaymarcher/VulkanSimpleRaymarcher.h"

/** Compares images and depth buffers with those of the raymarcher of the CPU */
class VulkanSimpleRaymarcherTest
    : public ::testing::TestWithParam<::testing::tuple<const char *, RaymarchingMethod>> {
  protected:
    static const int WIDTH = 160;
    static const int HEIGHT = 120;

    SimpleScene scene;
    RendererConfiguration quality;
    RGBImageUncompressed image;
    RGBImageUncompressed expectedImage;
    ZBuffer depth;
    ZBuffer expectedDepth;

    VulkanSimpleRaymarcherTest() : depth(WIDTH, HEIGHT), expectedDepth(WIDTH, HEIGHT)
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
        const java::String path = java::String("../../etc/geometry/mitscenes/") + name + ".ray";
        ReaderMitScene reader;
        reader.importEnvironment(path.c_str(), &scene);
        image.init(WIDTH, HEIGHT);
        expectedImage.init(WIDTH, HEIGHT);
        return scene.exportToSimpleSceneSnapshot(
            scene.getActiveCamera()->exportToCameraSnapshot(WIDTH, HEIGHT),
            scene.getActiveBackground());
    }

    static bool
    isDifferent(const RGBPixel &a, const RGBPixel &b)
    {
        const int red = static_cast<unsigned char>(a.getR()) - static_cast<unsigned char>(b.getR());
        const int green = static_cast<unsigned char>(a.getG()) - static_cast<unsigned char>(b.getG());
        const int blue = static_cast<unsigned char>(a.getB()) - static_cast<unsigned char>(b.getB());
        return std::abs(red) > 8 || std::abs(green) > 8 || std::abs(blue) > 8;
    }

    int
    countOtherColors()
    {
        int count = 0;
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                RGBPixel a;
                RGBPixel b;
                image.getPixelRgb(x, y, &a);
                expectedImage.getPixelRgb(x, y, &b);
                count += isDifferent(a, b) ? 1 : 0;
            }
        }
        return count;
    }

    int
    countOtherDepths() const
    {
        int count = 0;
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                count += std::fabs(depth.getDepth(x, y) - expectedDepth.getDepth(x, y)) > 1.0e-4 ? 1 : 0;
            }
        }
        return count;
    }
};

TEST_P(VulkanSimpleRaymarcherTest, RendersAsTheCpu)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    RaymarchingConfiguration configuration;
    configuration.setMethod(::testing::get<1>(GetParam()));
    // The hits of these methods are not on the surface. There, at the edges, the
    // constructive solids of the CPU take the leaf of the nearest crossing and
    // those of the GPU the one that gives the distance, and the normals of the
    // cones and of the torus are given by other formulas. The hits of enhanced
    // sphere tracing are five times farther, and a glass scene bends its rays by
    // those normals: `ApproachesTheCpuWithAFineTolerance` checks that it is so
    const bool isApproximate = configuration.getMethod() == RaymarchingMethod::FIXED_STEP ||
        RaymarchingMethodUtil::stopsAtPixelSize(configuration.getMethod());
    const double colorLimit =
        configuration.getMethod() == RaymarchingMethod::ENHANCED_SPHERE_TRACING ? 4.0e-2 : 5.0e-3;
    SimpleSceneSnapshot *snapshot = load(::testing::get<0>(GetParam()));

    ParallelRaymarcher expected;
    expected.setConfiguration(configuration);
    expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
    expected.dispose();
    for (int precision = 0; precision < 2; precision++) {
        VulkanSimpleRaymarcher raymarcher(*session);
        raymarcher.setConfiguration(configuration);
        raymarcher.setDoublePrecision(precision == 1);
        ASSERT_TRUE(raymarcher.setScene(*snapshot, quality));
        ASSERT_TRUE(raymarcher.execute(
            *snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));
        const double pixels = WIDTH * HEIGHT;
        // The hits are the same ones in double precision
        const double depthLimit = precision == 1 ? 0.0 : 5.0e-4;
        EXPECT_LE(countOtherDepths() / pixels, depthLimit) << "precision " << precision;
        EXPECT_LE(countOtherColors() / pixels, isApproximate ? colorLimit : depthLimit) << "precision " << precision;
    }
    delete snapshot;
}

static const char *const SCENES[] = {"sdf/arrow", "sdf/blob", "sdf/cones", "sdf/ellipsoid", "sdf/glass",
    "sdf/halfspace", "sdf/polyhedra", "sdf/polynomial", "sdf/prism", "sdf/torus", "sdf/tube", "sdf/voxels", "balls",
    "csg_lens", "heightfield_terrain", "quadric_ellipsoid"};

/** The scenes with most different colors have the same ones when the hits are on the surface */
TEST_F(VulkanSimpleRaymarcherTest, ApproachesTheCpuWithAFineTolerance)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::ENHANCED_SPHERE_TRACING);
    configuration.setClarityProportion(1.0e-7);
    static const char *const names[] = {"sdf/arrow", "sdf/cones", "sdf/glass", "csg_lens"};
    for (int i = 0; i < 4; i++) {
        SimpleSceneSnapshot *snapshot = load(names[i]);
        ParallelRaymarcher expected;
        expected.setConfiguration(configuration);
        expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
        expected.dispose();

        VulkanSimpleRaymarcher raymarcher(*session);
        raymarcher.setConfiguration(configuration);
        raymarcher.setDoublePrecision(true);
        ASSERT_TRUE(raymarcher.setScene(*snapshot, quality));
        ASSERT_TRUE(raymarcher.execute(*snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));
        EXPECT_EQ(countOtherDepths(), 0) << names[i];
        EXPECT_EQ(countOtherColors(), 0) << names[i];
        delete snapshot;
    }
}

/** The rays that the step limit ends take their best position */
TEST_F(VulkanSimpleRaymarcherTest, AbandonsTheRaysAsTheCpu)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::ENHANCED_SPHERE_TRACING);
    configuration.setMaximumSteps(10);
    SimpleSceneSnapshot *snapshot = load("sdf/torus");

    ParallelRaymarcher expected;
    expected.setConfiguration(configuration);
    expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
    expected.dispose();
    EXPECT_GT(expected.getMarchingStatistics().getRaysAtStepLimit(), 100);

    VulkanSimpleRaymarcher raymarcher(*session);
    raymarcher.setConfiguration(configuration);
    raymarcher.setDoublePrecision(true);
    ASSERT_TRUE(raymarcher.setScene(*snapshot, quality));
    ASSERT_TRUE(raymarcher.execute(*snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));
    EXPECT_EQ(countOtherDepths(), 0);
    delete snapshot;
}

/** The cells found by the ray tracing hardware are those of the walk along the grid */
TEST_F(VulkanSimpleRaymarcherTest, FindsTheVoxelsWithTheHardware)
{
    VulkanSession *session = getSession();
    if (session == nullptr || !session->isRayQueryEnabled()) {
        GTEST_SKIP() << "No device with ray queries";
    }
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::ANALYTIC_VOXELS);
    SimpleSceneSnapshot *snapshot = load("sdf/voxels");
    ParallelRaymarcher expected;
    expected.setConfiguration(configuration);
    expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
    expected.dispose();
    for (int precision = 0; precision < 2; precision++) {
        VulkanSimpleRaymarcher raymarcher(*session);
        raymarcher.setConfiguration(configuration);
        raymarcher.setDoublePrecision(precision == 1);
        raymarcher.setHardwareRayTracing(true);
        ASSERT_TRUE(raymarcher.setScene(*snapshot, quality));
        ASSERT_TRUE(raymarcher.execute(*snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));
        const int limit = precision == 1 ? 0 : 9;
        EXPECT_LE(countOtherDepths(), limit) << "precision " << precision;
        EXPECT_LE(countOtherColors(), limit) << "precision " << precision;
    }
    delete snapshot;
}

/** The constructive solids simplified by regions have the hits of the CPU, and of the complete expressions */
class VulkanCsgRegionsTest : public VulkanSimpleRaymarcherTest {
};

TEST_P(VulkanCsgRegionsTest, RendersAsTheCpu)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    RaymarchingConfiguration configuration;
    configuration.setMethod(::testing::get<1>(GetParam()));
    // Its hits depend on the steps, and their colors as in `RendersAsTheCpu` of the other scenes
    const bool isApproximate = RaymarchingMethodUtil::stopsAtPixelSize(configuration.getMethod());
    SimpleSceneSnapshot *snapshot = load(::testing::get<0>(GetParam()));
    ParallelRaymarcher expected;
    expected.setConfiguration(configuration);
    expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
    configuration.setRegionLevels(CsgRegionGrid::MAXIMUM_LEVELS);
    expected.setConfiguration(configuration);
    expected.execute(&image, &quality, snapshot, false, &depth, DepthBufferMode::OPENGL_DEPTH);
    if (!isApproximate) {
        EXPECT_EQ(countOtherDepths(), 0);
        EXPECT_LE(countOtherColors(), 2);
    }
    expected.execute(&expectedImage, &quality, snapshot, false, &expectedDepth, DepthBufferMode::OPENGL_DEPTH);
    expected.dispose();
    for (int precision = 0; precision < 2; precision++) {
        VulkanSimpleRaymarcher raymarcher(*session);
        raymarcher.setConfiguration(configuration);
        raymarcher.setDoublePrecision(precision == 1);
        ASSERT_TRUE(raymarcher.setScene(*snapshot, quality));
        ASSERT_TRUE(raymarcher.execute(
            *snapshot->getCameraSnapshot(), image, DepthBufferMode::OPENGL_DEPTH, &depth));
        const double limit = precision == 1 ? 0.0 : 5.0e-4 * WIDTH * HEIGHT;
        EXPECT_LE(countOtherDepths(), limit) << "precision " << precision;
        if (!isApproximate) {
            EXPECT_LE(countOtherColors(), limit) << "precision " << precision;
        }
    }
    delete snapshot;
}

/** The bodies without a distance are left out, and reported */
TEST_F(VulkanSimpleRaymarcherTest, OmitsTheMeshes)
{
    VulkanSession *session = getSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    SimpleSceneSnapshot *snapshot = load("quadmesh_test");
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::ANALYTIC_VOXELS);
    VulkanSimpleRaymarcher raymarcher(*session);
    raymarcher.setConfiguration(configuration);
    raymarcher.setHardwareRayTracing(true);
    EXPECT_TRUE(raymarcher.setScene(*snapshot, quality));
    EXPECT_GT(raymarcher.getUnsupportedFeatures().size(), 0);
    delete snapshot;
}

static std::string
nameOfCase(const ::testing::TestParamInfo<VulkanSimpleRaymarcherTest::ParamType> &info)
{
    std::string name = std::string(::testing::get<0>(info.param)) + "_" +
        RaymarchingMethodUtil::name(::testing::get<1>(info.param));
    for (char &c : name) {
        c = std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
    }
    return name;
}

INSTANTIATE_TEST_SUITE_P(Solids, VulkanSimpleRaymarcherTest,
    ::testing::Combine(::testing::ValuesIn(SCENES),
        ::testing::Values(RaymarchingMethod::FIXED_STEP, RaymarchingMethod::UNBOUNDING_SPHERES,
            RaymarchingMethod::GUARANTEED_INTERSECTIONS, RaymarchingMethod::INTERVAL_ARITHMETIC,
            RaymarchingMethod::SPHERE_TRACING, RaymarchingMethod::ENHANCED_SPHERE_TRACING,
            RaymarchingMethod::PLANAR_SPHERE_TRACING, RaymarchingMethod::SEGMENT_TRACING,
            RaymarchingMethod::ANALYTIC_VOXELS)),
    nameOfCase);

static const char *const CONSTRUCTIVE_SCENES[] = {"sdf/csg_regions", "sdf/glass", "csg_sculpture", "prism_csg"};

INSTANTIATE_TEST_SUITE_P(ConstructiveSolids, VulkanCsgRegionsTest,
    ::testing::Combine(::testing::ValuesIn(CONSTRUCTIVE_SCENES),
        ::testing::Values(RaymarchingMethod::UNBOUNDING_SPHERES, RaymarchingMethod::SPHERE_TRACING,
            RaymarchingMethod::ENHANCED_SPHERE_TRACING, RaymarchingMethod::PLANAR_SPHERE_TRACING,
            RaymarchingMethod::SEGMENT_TRACING)),
    nameOfCase);
