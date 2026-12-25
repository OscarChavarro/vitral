#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/StepperMotorGuideCsgFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

// C++ counterpart of Java's `StepperMotorGuideStrictValidationTest`.
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTopologySummary Summary;
typedef PolyhedralBoundedSolidValidationEngine Engine;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef StepperMotorGuideCsgFixture Fixture;

/**
The coupler fills the lower part of the sleeve: they share a wall of 32
faces and nothing else, so the volumes add up. The kernel used to leave
a loop with two edges in the maximized result.
*/
TEST(StepperMotorGuideStrictValidationTest, given_coincidentLegacyCouplerAndSleeve_when_defaultUnion_then_resultIsStrictAndTheVolumesAddUp)
{
    // 1. Arrange
    SolidPtr coupler = Fixture::createLegacyLowerCoupler();
    SolidPtr sleeve = Fixture::createLegacyBearingSleeve();
    double expected = Oracle::solidVolume(coupler.get()) +
        Oracle::solidVolume(sleeve.get());

    // Action
    SolidPtr result(Modeler::setOp(coupler.get(), sleeve.get(),
        Modeler::UNION, false, true));

    // Assert
    EXPECT_NEAR(expected, Oracle::solidVolume(result.get()), 1.0e-9);
    EXPECT_FALSE(Fixture::hasLoopWithFewerThanThreeDistinctEdges(result));
}

TEST(StepperMotorGuideStrictValidationTest, given_coincidentLegacyCouplerAndSleeve_when_explicitOptOut_then_strictValidationIsNotRun)
{
    // 1. Arrange
    SolidPtr coupler = Fixture::createLegacyLowerCoupler();
    SolidPtr sleeve = Fixture::createLegacyBearingSleeve();
    Engine::resetStrictValidationInvocationCount();

    // Action
    SolidPtr result(Modeler::setOp(coupler.get(), sleeve.get(),
        Modeler::UNION, false, true, false));
    long invocations = Engine::getStrictValidationInvocationCount();

    // Assert
    EXPECT_EQ(0, invocations);
    EXPECT_TRUE(Engine::validateStrict(result.get()));
}

TEST(StepperMotorGuideStrictValidationTest, given_coincidentLegacyCouplerAndSleeve_when_faceMaximizationIsDisabled_then_resultRemainsStrict)
{
    // 1. Arrange
    SolidPtr coupler = Fixture::createLegacyLowerCoupler();
    SolidPtr sleeve = Fixture::createLegacyBearingSleeve();

    // Action
    SolidPtr result(Modeler::setOp(coupler.get(), sleeve.get(),
        Modeler::UNION, false, false, true));

    // Assert
    ASSERT_NE(nullptr, result);
    EXPECT_FALSE(Fixture::hasLoopWithFewerThanThreeDistinctEdges(result));
}

TEST(StepperMotorGuideStrictValidationTest, given_correctedOperationOrder_when_buildingSteppedTube_then_itIsOneGenusOneShell)
{
    // Action
    SolidPtr result = Fixture::createCorrectedSteppedTube();
    Summary summary = Summary::from(result.get());

    // Assert
    EXPECT_EQ(1, summary.getShellCount()) << summary.toString().c_str();
    EXPECT_EQ(0, summary.getAdjustedEulerCharacteristic())
        << summary.toString().c_str();
    EXPECT_FALSE(Fixture::hasLoopWithFewerThanThreeDistinctEdges(result));
}

TEST(StepperMotorGuideStrictValidationTest, given_correctedFinalGuide_when_probingPocket_then_floorAndSteppedCavityArePreserved)
{
    // 1. Arrange
    double cx = Fixture::centerX();
    double cy = Fixture::centerY();
    double mm = Fixture::MILLIMETERS_TO_MODEL_UNITS;

    // Action
    SolidPtr result = Fixture::createCorrectedFinalGuide();
    Summary summary = Summary::from(result.get());

    // Assert
    EXPECT_EQ(1, summary.getShellCount()) << summary.toString().c_str();
    EXPECT_EQ(2, summary.getAdjustedEulerCharacteristic())
        << summary.toString().c_str();
    EXPECT_FALSE(Fixture::hasLoopWithFewerThanThreeDistinctEdges(result));
    // Upper 9.02 mm circular cavity.
    EXPECT_FALSE(Fixture::containsMaterialAt(result, cx + 4.0 * mm, cy,
        Fixture::transitionZ() + 1.0 * mm));
    // Below the transition, the truncated side of the D profile is solid.
    EXPECT_TRUE(Fixture::containsMaterialAt(result, cx + 2.35 * mm, cy,
        Fixture::transitionZ() - 1.0 * mm));
    // The pocket is open immediately above the base and closed below it.
    EXPECT_FALSE(Fixture::containsMaterialAt(result, cx, cy,
        Fixture::baseTopZ() + 0.5 * mm));
    EXPECT_TRUE(Fixture::containsMaterialAt(result, cx, cy,
        Fixture::baseTopZ() - 0.5 * mm));
}
