#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinHierarchyComparison.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLightTransport.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluator.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"

// VulkanLinkEvaluator against RefinementWorker, which evaluates the links with
// the CPU: in double precision the coefficients, the error and the visibility
// of each link are the same, and then the elements and their radiance are too.
// With VulkanLightTransport, the light and the oracle over the links that exist
// are computed by the device too.

namespace {

const double EPSILON = 1.0e-6;
const int ITERATIONS = 5;

struct Variant {
    const char *name;
    GalerkinBasisType basis;
    GalerkinErrorNorm norm;
    bool isVisibilityExact;
    double linkError;
};

const Variant VARIANTS[] = {
    {"linear", GalerkinBasisType::GALERKIN_LINEAR, GalerkinErrorNorm::POWER_ERROR, false, 0.0001},
    {"constant", GalerkinBasisType::GALERKIN_CONSTANT, GalerkinErrorNorm::RADIANCE_ERROR, false, 0.001},
    {"quadratic", GalerkinBasisType::GALERKIN_QUADRATIC, GalerkinErrorNorm::POWER_ERROR, true, 0.0003},
    {"cubic", GalerkinBasisType::GALERKIN_CUBIC, GalerkinErrorNorm::RADIANCE_ERROR, true, 0.0003}};

/** The faces of a scene as the device takes them */
class DeviceScene {
  public:
    PlanarFaceTable faces;
    java::ArrayList<int> faceIndices;
    java::ArrayList<double> bounds;
    BinnedSahHierarchy hierarchy;

    explicit DeviceScene(const GalerkinFaceTable &table)
    {
        java::ArrayList<double> boxes;
        for (int i = 0; i < table.getNumberOfFaces(); i++) {
            const AxisAlignedBoundingBox &box = table.getBounds(i);
            for (int k = 0; k < 3; k++) {
                boxes.add(box.getMin().component(k) - 1e-3);
            }
            for (int k = 0; k < 3; k++) {
                boxes.add(box.getMax().component(k) + 1e-3);
            }
        }
        hierarchy.build(boxes);
        for (int i = 0; i < table.getNumberOfFaces(); i++) {
            const int face = hierarchy.getPrimitiveOrder().get(i);
            faceIndices.add(face);
            faces.addFace(table.getFace(face));
            for (int k = 0; k < 6; k++) {
                bounds.add(boxes.get(6 * face + k));
            }
        }
        faces.close();
    }
};

/** A room with a light, a block in the middle and a triangle */
void
bindScene(GalerkinTestScene &scene, GalerkinSolver &solver, const Variant &variant)
{
    scene.addRoom(0.5, 0);
    scene.addCeiling(0.35, 0.35, 0.95, 0.3, 0, 10.0 * M_PI);
    scene.addFloor(0.3, 0.3, 0.4, 0.4, 0.5, 0);
    scene.addCeiling(0.3, 0.3, 0.2, 0.4, 0.5, 0);
    scene.addRectangle(Vector3Dd(0.3, 0.3, 0.2), Vector3Dd(0.4, 0, 0), Vector3Dd(0, 0, 0.2), 0.5, 0);
    scene.addTriangle(Vector3Dd(0.1, 0.7, 0.3), Vector3Dd(0.4, 0.8, 0.35), Vector3Dd(0.15, 0.95, 0.5), 0.7, 0);
    scene.groupFaces(3);
    scene.bind(&solver);
    GalerkinState *state = solver.getState();
    state->setRelLinkErrorThreshold(variant.linkError);
    state->setRelMinElemArea(0.0003);
    state->setBasisType(variant.basis);
    state->setErrorNorm(variant.norm);
    state->setExactVisibility(variant.isVisibilityExact);
    state->setClustered(1);
    state->setLazyLinking(0);
    state->setClusteringStrategy(GalerkinClusteringStrategy::ISOTROPIC);
    state->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
    state->setNumberOfThreads(4);
}

void
solve(GalerkinSolver &solver)
{
    solver.initialize();
    for (int i = 0; i < ITERATIONS; i++) {
        solver.doStep(false, EPSILON);
    }
}

void
compareWithTheCpu(const bool isDoublePrecision, const bool isHardware, const bool isTransportOnDevice)
{
    VulkanComputeDevice device;
    if (!device.open(isDoublePrecision, isHardware, "build/etc/spir-v", "")) {
        GTEST_SKIP() << device.getProblem().c_str();
    }
    for (const Variant &variant : VARIANTS) {
        SCOPED_TRACE(variant.name);
        // 1. Arrange
        GalerkinTestScene hostScene;
        GalerkinTestScene deviceScene;
        GalerkinSolver host;
        GalerkinSolver onDevice;
        bindScene(hostScene, host, variant);
        bindScene(deviceScene, onDevice, variant);
        const DeviceScene faces(deviceScene.getFaces());
        VulkanLinkEvaluator evaluator(&device);
        ASSERT_TRUE(evaluator.create(faces.faces, faces.faceIndices, faces.hierarchy, faces.bounds))
            << evaluator.getProblem().c_str();
        onDevice.setLinkEvaluator(&evaluator);
        VulkanLightTransport transport(&device, &evaluator);
        if (isTransportOnDevice) {
            ASSERT_TRUE(transport.create()) << transport.getProblem().c_str();
            onDevice.setLightTransport(&transport, false);
        }

        // 2. Action
        solve(host);
        solve(onDevice);
        EXPECT_EQ(isTransportOnDevice, onDevice.isSolutionOnDevice());
        onDevice.readSolution();
        EXPECT_FALSE(onDevice.isSolutionOnDevice());

        // 3. Assert
        EXPECT_GT(evaluator.getNumberOfPairs(), 1000);
        const long long expectedRays = host.getState()->getShadowStatistics()->getShadowRays();
        const long long rays = onDevice.getState()->getShadowStatistics()->getShadowRays();
        if (isDoublePrecision) {
            EXPECT_EQ(expectedRays, rays);
            expectSameHierarchy(host.getState(), onDevice.getState());
            if (testing::Test::HasFatalFailure()) {
                return;
            }
        }
        else {
            // The rounding changes some decisions of the oracle, not the light
            EXPECT_NEAR(static_cast<double>(expectedRays), static_cast<double>(rays), 0.02 * expectedRays);
            const double expected = host.getTopCluster()->getRadiance()[0].getR();
            EXPECT_GT(expected, 0.0);
            EXPECT_NEAR(expected, onDevice.getTopCluster()->getRadiance()[0].getR(), 1.0e-3 * expected);
        }
    }
}

/** The number of the element of a face in the table */
int
elementOfFace(const GalerkinState *state, const int face)
{
    for (int i = 0; i < state->getElements()->size(); i++) {
        const LinkEvaluatorElement element(state->getElements()->getElement(i), state);
        if (!element.isCluster() && element.getFace() == face) {
            return i;
        }
    }
    return -1;
}

}

TEST(VulkanLinkEvaluatorTest, given_doublePrecision_when_solving_then_theLinksAreTheOnesOfTheCpu)
{
    compareWithTheCpu(true, false, false);
}

TEST(VulkanLinkEvaluatorTest, given_doublePrecisionAndHardware_when_solving_then_theLinksAreTheOnesOfTheCpu)
{
    compareWithTheCpu(true, true, false);
}

TEST(VulkanLinkEvaluatorTest, given_singlePrecision_when_solving_then_theLightIsTheOneOfTheCpu)
{
    compareWithTheCpu(false, false, false);
}

TEST(VulkanLinkEvaluatorTest, given_singlePrecisionAndHardware_when_solving_then_theLightIsTheOneOfTheCpu)
{
    compareWithTheCpu(false, true, false);
}

TEST(VulkanLinkEvaluatorTest, given_doublePrecisionAndTransport_when_solving_then_theLightIsTheOneOfTheCpu)
{
    compareWithTheCpu(true, false, true);
}

TEST(VulkanLinkEvaluatorTest, given_singlePrecisionHardwareAndTransport_when_solving_then_theLightIsTheOneOfTheCpu)
{
    compareWithTheCpu(false, true, true);
}

TEST(VulkanLinkEvaluatorTest, given_singlePrecision_when_aFaceTouchesTheNodes_then_itDoesNotHideThem)
{
    VulkanComputeDevice device;
    if (!device.open(false, false, "build/etc/spir-v", "")) {
        GTEST_SKIP() << device.getProblem().c_str();
    }
    // 1. Arrange: two faces in one plane, one for each side, between a floor
    // and a ceiling, with coordinates that single precision rounds
    const double height = 1.03;
    GalerkinTestScene scene;
    const int up = scene.addFloor(4.1, 6.1, height, 8.3, 0.5, 0);
    const int down = scene.addCeiling(4.1, 6.1, height, 8.3, 0.5, 0);
    const int floor = scene.addFloor(6.7, 8.7, 0.013, 3.1, 0.5, 1);
    const int ceiling = scene.addCeiling(6.7, 8.7, 2.017, 3.1, 0.5, 1);
    scene.groupFaces(2);
    GalerkinSolver solver;
    scene.bind(&solver);
    solver.getState()->setClustered(1);
    solver.getState()->setExactVisibility(false);
    solver.initialize();
    const GalerkinState *state = solver.getState();
    const DeviceScene faces(scene.getFaces());
    VulkanLinkEvaluator evaluator(&device);
    ASSERT_TRUE(evaluator.create(faces.faces, faces.faceIndices, faces.hierarchy, faces.bounds))
        << evaluator.getProblem().c_str();
    const int pairs[5][2] = {{up, ceiling}, {ceiling, up}, {down, floor}, {floor, down}, {floor, ceiling}};

    // 2. Action
    const int size = state->getElements()->size();
    evaluator.start(LinkEvaluatorSettings(state, EPSILON), true);
    evaluator.commitElements();
    evaluator.addElements(size);
    for (int i = 0; i < size; i++) {
        const LinkEvaluatorElement element(state->getElements()->getElement(i), state);
        const ColorRgb radiance[2];
        evaluator.setElement(i, element);
        evaluator.setRadiance(i, element.isCluster() ? 2 : 1, radiance);
    }
    evaluator.commitElements();
    evaluator.place(1, 5);
    for (int i = 0; i < 5; i++) {
        evaluator.setPair(1, i, elementOfFace(state, pairs[i][0]), elementOfFace(state, pairs[i][1]), false);
    }
    evaluator.submit(1);
    evaluator.wait(1);

    // 3. Assert: only the last pair has something between its faces
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(255, static_cast<int>(evaluator.getEvaluation(1, i).getVisibility())) << "pair " << i;
        EXPECT_GT(evaluator.getEvaluation(1, i).getShadowRays(), 0);
        double coefficient = 0.0;
        evaluator.copyCoefficients(1, i, 1, &coefficient);
        EXPECT_GT(coefficient, 0.0);
    }
    EXPECT_EQ(0, static_cast<int>(evaluator.getEvaluation(1, 4).getVisibility()));
}
