import { describe, expect, it } from "vitest";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";
import { StepperMotorGuideCsgFixture } from "./StepperMotorGuideCsgFixture.js";

/**
Harness accommodation: JUnit has no per-test time budget; the stepper-guide
fixture chains several strict boolean operations on 32/64-sided profiles.
*/
const GUIDE_TIMEOUT_MS = 900_000;

describe("StepperMotorGuideStrictValidationTest", () => {
    /**
    The coupler fills the lower part of the sleeve: they share a wall of 32
    faces and nothing else, so the volumes add up. The kernel used to leave
    a loop with two edges in the maximized result.
    */
    it(
        "given_coincidentLegacyCouplerAndSleeve_when_defaultUnion_then_resultIsStrictAndTheVolumesAddUp",
        () => {
            // 1. Arrange
            const coupler = StepperMotorGuideCsgFixture.createLegacyLowerCoupler();
            const sleeve = StepperMotorGuideCsgFixture.createLegacyBearingSleeve();
            const expected =
                PolyhedralBoundedSolidVolumeOracle.solidVolume(coupler) +
                PolyhedralBoundedSolidVolumeOracle.solidVolume(sleeve);

            // Action
            const result = PolyhedralBoundedSolidModeler.setOp(
                coupler,
                sleeve,
                PolyhedralBoundedSolidModeler.UNION,
                false,
                true,
            );

            // Assert
            expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - expected)).toBeLessThanOrEqual(
                1.0e-9,
            );
            expect(StepperMotorGuideCsgFixture.hasLoopWithFewerThanThreeDistinctEdges(result)).toBe(false);
        },
        GUIDE_TIMEOUT_MS,
    );

    it(
        "given_coincidentLegacyCouplerAndSleeve_when_explicitOptOut_then_strictValidationIsNotRun",
        () => {
            // 1. Arrange
            const coupler = StepperMotorGuideCsgFixture.createLegacyLowerCoupler();
            const sleeve = StepperMotorGuideCsgFixture.createLegacyBearingSleeve();
            PolyhedralBoundedSolidValidationEngine.resetStrictValidationInvocationCount();

            // Action
            const result = PolyhedralBoundedSolidModeler.setOp(
                coupler,
                sleeve,
                PolyhedralBoundedSolidModeler.UNION,
                false,
                true,
                false,
            );
            const invocations = PolyhedralBoundedSolidValidationEngine.getStrictValidationInvocationCount();

            // Assert
            expect(invocations).toBe(0n);
            expect(PolyhedralBoundedSolidValidationEngine.validateStrict(result)).toBe(true);
        },
        GUIDE_TIMEOUT_MS,
    );

    it(
        "given_coincidentLegacyCouplerAndSleeve_when_faceMaximizationIsDisabled_then_resultRemainsStrict",
        () => {
            // Action
            const result = PolyhedralBoundedSolidModeler.setOp(
                StepperMotorGuideCsgFixture.createLegacyLowerCoupler(),
                StepperMotorGuideCsgFixture.createLegacyBearingSleeve(),
                PolyhedralBoundedSolidModeler.UNION,
                false,
                false,
                true,
            );

            // Assert
            expect(result).not.toBeNull();
            expect(StepperMotorGuideCsgFixture.hasLoopWithFewerThanThreeDistinctEdges(result)).toBe(false);
        },
        GUIDE_TIMEOUT_MS,
    );

    it(
        "given_correctedOperationOrder_when_buildingSteppedTube_then_itIsOneGenusOneShell",
        () => {
            // 1. Arrange
            const result = StepperMotorGuideCsgFixture.createCorrectedSteppedTube();

            // Action
            const summary = PolyhedralBoundedSolidTopologySummary.from(result);

            // Assert
            expect(summary.getShellCount(), "corrected stepped tube: " + summary).toBe(1);
            expect(summary.getAdjustedEulerCharacteristic(), "corrected stepped tube: " + summary).toBe(0);
            expect(StepperMotorGuideCsgFixture.hasLoopWithFewerThanThreeDistinctEdges(result)).toBe(false);
        },
        GUIDE_TIMEOUT_MS,
    );

    it(
        "given_correctedFinalGuide_when_probingPocket_then_floorAndSteppedCavityArePreserved",
        () => {
            // 1. Arrange
            const result = StepperMotorGuideCsgFixture.createCorrectedFinalGuide();

            // Action
            const summary = PolyhedralBoundedSolidTopologySummary.from(result);

            // Assert
            const cx = StepperMotorGuideCsgFixture.centerX();
            const cy = StepperMotorGuideCsgFixture.centerY();
            const mm = StepperMotorGuideCsgFixture.MILLIMETERS_TO_MODEL_UNITS;
            expect(summary.getShellCount(), "corrected final guide: " + summary).toBe(1);
            expect(summary.getAdjustedEulerCharacteristic(), "corrected final guide: " + summary).toBe(2);
            expect(StepperMotorGuideCsgFixture.hasLoopWithFewerThanThreeDistinctEdges(result)).toBe(false);

            // Action
            const firstContainsMaterialAt = StepperMotorGuideCsgFixture.containsMaterialAt(
                result,
                cx + 4.0 * mm,
                cy,
                StepperMotorGuideCsgFixture.TRANSITION_Z + 1.0 * mm,
            );
            const secondContainsMaterialAt = StepperMotorGuideCsgFixture.containsMaterialAt(
                result,
                cx + 2.35 * mm,
                cy,
                StepperMotorGuideCsgFixture.TRANSITION_Z - 1.0 * mm,
            );
            const thirdContainsMaterialAt = StepperMotorGuideCsgFixture.containsMaterialAt(
                result,
                cx,
                cy,
                StepperMotorGuideCsgFixture.BASE_TOP_Z + 0.5 * mm,
            );
            const fourthContainsMaterialAt = StepperMotorGuideCsgFixture.containsMaterialAt(
                result,
                cx,
                cy,
                StepperMotorGuideCsgFixture.BASE_TOP_Z - 0.5 * mm,
            );

            // Assert
            // Upper 9.02 mm circular cavity.
            expect(firstContainsMaterialAt).toBe(false);
            // Below the transition, the truncated side of the D profile is solid.
            expect(secondContainsMaterialAt).toBe(true);
            // The pocket is open immediately above the base and closed below it.
            expect(thirdContainsMaterialAt).toBe(false);
            expect(fourthContainsMaterialAt).toBe(true);
        },
        GUIDE_TIMEOUT_MS,
    );
});
