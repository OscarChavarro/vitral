package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

class StepperMotorGuideStrictValidationTest
{
    /**
    The coupler fills the lower part of the sleeve: they share a wall of 32
    faces and nothing else, so the volumes add up. The kernel used to leave
    a loop with two edges in the maximized result.
    */
    @Test
    void given_coincidentLegacyCouplerAndSleeve_when_defaultUnion_then_resultIsStrictAndTheVolumesAddUp()
    {
        // 1. Arrange
        PolyhedralBoundedSolid coupler =
            StepperMotorGuideCsgFixture.createLegacyLowerCoupler();
        PolyhedralBoundedSolid sleeve =
            StepperMotorGuideCsgFixture.createLegacyBearingSleeve();
        double expected =
            PolyhedralBoundedSolidVolumeOracle.solidVolume(coupler) +
            PolyhedralBoundedSolidVolumeOracle.solidVolume(sleeve);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            coupler, sleeve, PolyhedralBoundedSolidModeler.UNION,
            false, true);

        // Assert
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(expected, offset(1.0e-9));
        assertThat(StepperMotorGuideCsgFixture
            .hasLoopWithFewerThanThreeDistinctEdges(result)).isFalse();
    }

    @Test
    void given_coincidentLegacyCouplerAndSleeve_when_explicitOptOut_then_strictValidationIsNotRun()
    {
        // 1. Arrange
        PolyhedralBoundedSolid coupler =
            StepperMotorGuideCsgFixture.createLegacyLowerCoupler();
        PolyhedralBoundedSolid sleeve =
            StepperMotorGuideCsgFixture.createLegacyBearingSleeve();
        PolyhedralBoundedSolidValidationEngine
            .resetStrictValidationInvocationCount();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            coupler, sleeve,
            PolyhedralBoundedSolidModeler.UNION, false, true, false);
        long invocations = PolyhedralBoundedSolidValidationEngine
            .getStrictValidationInvocationCount();

        // Assert
        assertThat(invocations).isZero();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
    }

    @Test
    void given_coincidentLegacyCouplerAndSleeve_when_faceMaximizationIsDisabled_then_resultRemainsStrict()
    {
        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            StepperMotorGuideCsgFixture.createLegacyLowerCoupler(),
            StepperMotorGuideCsgFixture.createLegacyBearingSleeve(),
            PolyhedralBoundedSolidModeler.UNION, false, false, true);

        // Assert
        assertThat(result).isNotNull();
        assertThat(StepperMotorGuideCsgFixture
            .hasLoopWithFewerThanThreeDistinctEdges(result)).isFalse();
    }

    @Test
    void given_correctedOperationOrder_when_buildingSteppedTube_then_itIsOneGenusOneShell()
    {
        // Action
        PolyhedralBoundedSolid result =
            StepperMotorGuideCsgFixture.createCorrectedSteppedTube();

        // Assert
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(result);

        assertThat(summary.getShellCount())
            .as("corrected stepped tube: " + summary).isEqualTo(1);
        assertThat(summary.getAdjustedEulerCharacteristic())
            .as("corrected stepped tube: " + summary).isZero();
        assertThat(StepperMotorGuideCsgFixture
            .hasLoopWithFewerThanThreeDistinctEdges(result)).isFalse();
    }

    @Test
    void given_correctedFinalGuide_when_probingPocket_then_floorAndSteppedCavityArePreserved()
    {
        // 1. Arrange
        double cx = StepperMotorGuideCsgFixture.centerX();
        double cy = StepperMotorGuideCsgFixture.centerY();
        double mm = StepperMotorGuideCsgFixture.MILLIMETERS_TO_MODEL_UNITS;

        // Action
        PolyhedralBoundedSolid result =
            StepperMotorGuideCsgFixture.createCorrectedFinalGuide();

        // Assert
        PolyhedralBoundedSolidTopologySummary summary =
            PolyhedralBoundedSolidTopologySummary.from(result);

        assertThat(summary.getShellCount())
            .as("corrected final guide: " + summary).isEqualTo(1);
        assertThat(summary.getAdjustedEulerCharacteristic())
            .as("corrected final guide: " + summary).isEqualTo(2);
        assertThat(StepperMotorGuideCsgFixture
            .hasLoopWithFewerThanThreeDistinctEdges(result)).isFalse();

        // Action
        boolean isFirstContained = StepperMotorGuideCsgFixture.containsMaterialAt(
            result, cx + 4.0 * mm, cy,
            StepperMotorGuideCsgFixture.TRANSITION_Z + 1.0 * mm);
        boolean isSecondContained = StepperMotorGuideCsgFixture.containsMaterialAt(
            result, cx + 2.35 * mm, cy,
            StepperMotorGuideCsgFixture.TRANSITION_Z - 1.0 * mm);
        boolean isThirdContained = StepperMotorGuideCsgFixture.containsMaterialAt(
            result, cx, cy,
            StepperMotorGuideCsgFixture.BASE_TOP_Z + 0.5 * mm);
        boolean isFourthContained = StepperMotorGuideCsgFixture.containsMaterialAt(
            result, cx, cy,
            StepperMotorGuideCsgFixture.BASE_TOP_Z - 0.5 * mm);

        // Assert
        // Upper 9.02 mm circular cavity.
        assertThat(isFirstContained).isFalse();
        // Below the transition, the truncated side of the D profile is solid.
        assertThat(isSecondContained).isTrue();
        // The pocket is open immediately above the base and closed below it.
        assertThat(isThirdContained).isFalse();
        assertThat(isFourthContained).isTrue();
    }
}
