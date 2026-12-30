#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/Random.h"

#include "support/VulkanShaderQueries.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/SurfaceShadingPoint.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/BasisQuadGalerkin.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/BasisTriGalerkin.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanCameraRayPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPhongMaterialPacker.h"

// The modules of light transport of etc/vulkanShaders against the classes that
// they copy. In double precision the numbers are the same, but for the ones
// that go through the transcendental functions of real.glsl.

namespace {

// Of transportQuery.comp
const int QUERY_SIZE = 12;
const int ANSWER_SIZE = 16;
const int NUMBERS_BEFORE = 2;
const int RAND48 = 0;
const int STRATIFIED = 1;
const int CAMERA_RAY = 2;
const int PHONG = 3;
const int GALERKIN_BASIS = 4;

const int NUMBER_OF_QUERIES = 2000;
const double NORMALIZATION_EPSILON = 1e-6;
const double TRANSCENDENTAL_TOLERANCE = 1e-9;

class VulkanTransportTest : public ::testing::Test {
  protected:
    VulkanGeometryTables tables;
    java::ArrayList<double> queries;
    java::ArrayList<double> answers;
    java::Random random;
    Camera camera;

    VulkanTransportTest() : random(1986)
    {
        camera.setPosition(Vector3Dd(8.16, 1.99, 0.81));
        camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(-1.72, 2.63, -0.44));
        camera.setFov(37);
        camera.updateViewportResize(640, 360);
        camera.updateVectors();
        for (int i = 0; i < NUMBERS_BEFORE; i++) {
            tables.addNumber(-1000);
        }
        VulkanCameraRayPacker::pack(camera, NORMALIZATION_EPSILON, tables);
    }

    void addQuery(const double *values, const int count)
    {
        for (int i = 0; i < QUERY_SIZE; i++) {
            queries.add(i < count ? values[i] : 0.0);
        }
    }

    Vector3Dd randomDirection()
    {
        const double x = 2 * random.nextDouble() - 1;
        const double y = 2 * random.nextDouble() - 1;
        const double z = 2 * random.nextDouble() - 1;
        return Vector3Dd(x, y, z + 1e-3).normalized();
    }

    /** @return false without a device */
    bool run(const int kind, const int target, const bool isDoublePrecision)
    {
        VulkanSession *session = VulkanShaderQueries::getSharedSession();
        if (session == nullptr) {
            return false;
        }
        VulkanShaderQueries shader(
            *session, isDoublePrecision, "transportQuery.comp", QUERY_SIZE, ANSWER_SIZE);
        const bool isRun = shader.load(tables, 0, VK_NULL_HANDLE) && shader.run(kind, target, queries, answers);
        EXPECT_TRUE(isRun);
        return isRun;
    }

    const double *query(const int i) const { return &queries.get(QUERY_SIZE * i); }
    const double *answer(const int i) const { return &answers.get(ANSWER_SIZE * i); }

    /** Compares the material with the CPU, for random directions */
    void compareMaterial(const PhongMaterial &material);
};

void
expectVector(const Vector3Dd &expected, const double *actual, const int i)
{
    ASSERT_EQ(expected.x(), actual[0]) << i;
    ASSERT_EQ(expected.y(), actual[1]) << i;
    ASSERT_EQ(expected.z(), actual[2]) << i;
}

void
expectNear(const double expected, const double actual, const int i)
{
    ASSERT_NEAR(expected, actual, TRANSCENDENTAL_TOLERANCE * std::fmax(1.0, std::fabs(expected))) << i;
}

void
VulkanTransportTest::compareMaterial(const PhongMaterial &material)
{
    // 1. Arrange
    ASSERT_TRUE(VulkanPhongMaterialPacker::isSupported(material));
    java::ArrayList<double> numbers;
    VulkanPhongMaterialPacker::pack(material, numbers);
    const long int expectedNumbers = VulkanPhongMaterialPacker::NUMBERS;
    ASSERT_EQ(expectedNumbers, numbers.size());
    const int target = (int)tables.getNumbers().size();
    for (int i = 0; i < numbers.size(); i++) {
        tables.addNumber(numbers.get(i));
    }
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const Vector3Dd normal = randomDirection();
        const Vector3Dd incoming = randomDirection();
        const Vector3Dd outgoing = randomDirection();
        const double values[QUERY_SIZE] = {normal.x(), normal.y(), normal.z(), incoming.x(), incoming.y(),
            incoming.z(), outgoing.x(), outgoing.y(), outgoing.z(), random.nextDouble(), random.nextDouble(),
            random.nextBoolean() ? 1.0 : 0.0};
        addQuery(values, QUERY_SIZE);
    }

    // 2. Action
    if (!run(PHONG, target, true)) {
        GTEST_SKIP() << "without a Vulkan device";
    }

    // 3. Assert
    int produced = 0;
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double *q = query(i);
        const double *a = answer(i);
        const Vector3Dd zero(0, 0, 0);
        const SurfaceShadingPoint point(Vector3Dd(q[0], q[1], q[2]), true, zero, false);
        const Vector3Dd incoming(q[3], q[4], q[5]);
        const Vector3Dd outgoing(q[6], q[7], q[8]);
        const int all = ScatteringComponent::SCATTERING_ALL;
        double density = 0;
        const Vector3Dd sampled = material.scatteringSample(
            point, nullptr, nullptr, incoming, q[11] != 0, all, q[9], q[10], &density);
        ASSERT_NO_FATAL_FAILURE(expectNear(density, a[3], i));
        if (density > 0) {
            produced++;
            ASSERT_NO_FATAL_FAILURE(expectNear(sampled.x(), a[0], i));
            ASSERT_NO_FATAL_FAILURE(expectNear(sampled.y(), a[1], i));
            ASSERT_NO_FATAL_FAILURE(expectNear(sampled.z(), a[2], i));
        }
        double survival = 0;
        material.scatteringDensity(point, nullptr, nullptr, incoming, outgoing, all, &density, &survival);
        ASSERT_NO_FATAL_FAILURE(expectNear(density, a[4], i));
        ASSERT_EQ(survival, a[5]) << i;
        const ColorRgb value = material.scatteringEvaluate(point, nullptr, nullptr, incoming, outgoing, all);
        ASSERT_NO_FATAL_FAILURE(expectNear(value.getR(), a[6], i));
        ASSERT_NO_FATAL_FAILURE(expectNear(value.getG(), a[7], i));
        ASSERT_NO_FATAL_FAILURE(expectNear(value.getB(), a[8], i));
        const ColorRgb emitted =
            material.emissionEvaluate(&point, outgoing, ScatteringComponent::DIFFUSE, nullptr);
        ASSERT_EQ(emitted.getR(), a[9]) << i;
        ASSERT_EQ(emitted.getG(), a[10]) << i;
        ASSERT_EQ(emitted.getB(), a[11]) << i;
    }
    if (material.getReflection() != nullptr) {
        EXPECT_GT(produced, NUMBER_OF_QUERIES / 10);
    }
}

}

TEST_F(VulkanTransportTest, given_aStateOfRand48_when_itSkipsNumbers_then_theNextOnesAreThoseOfTheCpu)
{
    // 1. Arrange
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double values[4] = {(double)random.nextInt(65536), (double)random.nextInt(65536),
            (double)random.nextInt(65536), (double)random.nextInt(3000)};
        addQuery(values, 4);
    }

    // 2. Action
    if (!run(RAND48, 0, true)) {
        GTEST_SKIP() << "without a Vulkan device";
    }

    // 3. Assert
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double *q = query(i);
        unsigned short state[3] = {(unsigned short)q[0], (unsigned short)q[1], (unsigned short)q[2]};
        for (int k = 0; k < q[3]; k++) {
            Rand48::erand48(state);
        }
        for (int k = 0; k < 4; k++) {
            ASSERT_EQ(Rand48::erand48(state), answer(i)[k]) << i;
        }
    }
}

TEST_F(VulkanTransportTest, given_aSequence_when_theSquareIsSampled_then_theSamplesAreThoseOfTheCpu)
{
    // 1. Arrange
    const int samples[4] = {1, 4, 6, 7};
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        int columns;
        int rows;
        StratifiedSampling2D::getNumberOfDivisions(samples[i % 4], &columns, &rows);
        ASSERT_EQ(samples[i % 4], columns * rows);
        const double values[3] = {(double)random.nextInt(2000000000), (double)columns, (double)rows};
        addQuery(values, 3);
    }

    // 2. Action
    if (!run(STRATIFIED, 0, true)) {
        GTEST_SKIP() << "without a Vulkan device";
    }

    // 3. Assert
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        SplitMix64Sequence sequence;
        sequence.startSequence((unsigned)query(i)[0]);
        StratifiedSampling2D sampling(samples[i % 4]);
        for (int k = 0; k < samples[i % 4] + 1; k++) {
            double x;
            double y;
            sampling.sample(&x, &y, &sequence);
            ASSERT_EQ(x, answer(i)[2 * k]) << i;
            ASSERT_EQ(y, answer(i)[2 * k + 1]) << i;
        }
    }
}

TEST_F(VulkanTransportTest, given_aCamera_when_aPositionIsAsked_then_theRayIsThatOfTheCpu)
{
    // 1. Arrange
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double values[2] = {640 * random.nextDouble(), 360 * random.nextDouble()};
        addQuery(values, 2);
    }

    // 2. Action
    if (!run(CAMERA_RAY, 0, true)) {
        GTEST_SKIP() << "without a Vulkan device";
    }

    // 3. Assert
    const CameraRaySampler sampler(camera);
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const Vector3Dd direction = sampler.generateDirection(query(i)[0], query(i)[1]);
        ASSERT_NO_FATAL_FAILURE(expectVector(sampler.getEyePosition(), answer(i), i));
        ASSERT_NO_FATAL_FAILURE(expectVector(direction, answer(i) + 3, i));
        ASSERT_NO_FATAL_FAILURE(expectVector(direction.normalized(NORMALIZATION_EPSILON), answer(i) + 6, i));
    }
}

TEST_F(VulkanTransportTest, given_aGlossyMaterial_when_itScatters_then_itDoesAsTheCpu)
{
    const PhongMaterial material("glossy", new PhongLobe(ColorRgb(0.3, 0.2, 0.1), ColorRgb(0.25, 0.3, 0.35), 40),
        nullptr, nullptr, nullptr, false);
    compareMaterial(material);
}

TEST_F(VulkanTransportTest, given_aDiffuseLight_when_itScatters_then_itDoesAsTheCpu)
{
    const PhongMaterial material("light", new PhongLobe(ColorRgb(0.5, 0.6, 0.7), ColorRgb(0, 0, 0), 1), nullptr,
        new PhongLobe(ColorRgb(10, 9, 8), ColorRgb(0, 0, 0), 1), nullptr, true);
    compareMaterial(material);
}

TEST_F(VulkanTransportTest, given_aMaterialThatOnlyEmits_when_itScatters_then_itDoesAsTheCpu)
{
    const PhongMaterial material("lamp", nullptr, nullptr,
        new PhongLobe(ColorRgb(3, 2, 1), ColorRgb(0, 0, 0), 1), nullptr, true);
    compareMaterial(material);
}

TEST_F(VulkanTransportTest, given_aTransmittingMaterial_when_itIsAsked_then_itIsNotSupported)
{
    const PhongMaterial material("glass", new PhongLobe(ColorRgb(0, 0, 0), ColorRgb(0.1, 0.1, 0.1), 500),
        new PhongLobe(ColorRgb(0, 0, 0), ColorRgb(0.9, 0.9, 0.9), 500), nullptr, nullptr, false);
    EXPECT_FALSE(VulkanPhongMaterialPacker::isSupported(material));
}

TEST_F(VulkanTransportTest, given_theGalerkinBases_when_theyAreEvaluated_then_theValuesAreThoseOfTheCpu)
{
    // 1. Arrange
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double values[3] = {(double)(i % 10), random.nextDouble(), random.nextDouble()};
        addQuery(values, 3);
    }

    // 2. Action
    if (!run(GALERKIN_BASIS, 0, true)) {
        GTEST_SKIP() << "without a Vulkan device";
    }

    // 3. Assert
    for (int i = 0; i < NUMBER_OF_QUERIES; i++) {
        const double *q = query(i);
        ASSERT_EQ(BasisQuadGalerkin::instance().getFunction((int)q[0])(q[1], q[2]), answer(i)[0]) << i;
        ASSERT_EQ(BasisTriGalerkin::instance().getFunction((int)q[0])(q[1], q[2]), answer(i)[1]) << i;
    }
}
