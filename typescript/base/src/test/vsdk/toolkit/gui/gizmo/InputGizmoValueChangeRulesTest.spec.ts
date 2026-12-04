import { describe, expect, it } from "vitest";
import { InputGizmoValueChangeRules } from "vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.js";

/**
Exercises the step levels, grid restriction and circular range of
`InputGizmoValueChangeRules`.
 */
describe("InputGizmoValueChangeRulesTest", () => {
    function closeTo(actual: number, expected: number, offset: number): void {
        expect(Math.abs(actual - expected)).toBeLessThanOrEqual(offset);
    }

    const EPS = 1.0e-9;

    it("given_translationRules_when_asked_then_hasTheExpectedLevelsAndNoRestrictions", () => {
        // 1. Arrange
        let rules = InputGizmoValueChangeRules.forTranslation();

        // Action
        const levelOneStep = rules.getLevelOneStep();
        const levelTwoStep = rules.getLevelTwoStep();
        const levelThreeStep = rules.getLevelThreeStep();
        const isGridRestrictionEnabled = rules.isGridRestrictionEnabled();
        const isCircular = rules.isCircular();

        // Assert
        closeTo(levelOneStep, 0.1, EPS);
        closeTo(levelTwoStep, 1.0, EPS);
        closeTo(levelThreeStep, 5.0, EPS);
        expect(isGridRestrictionEnabled).toBe(false);
        expect(isCircular).toBe(false);
    });

    it("given_rotationRules_when_asked_then_hasTheExpectedLevelsAndIsCircular", () => {
        // 1. Arrange
        let rules = InputGizmoValueChangeRules.forRotation();

        // Action
        const levelOneStep = rules.getLevelOneStep();
        const levelTwoStep = rules.getLevelTwoStep();
        const levelThreeStep = rules.getLevelThreeStep();
        const isCircular = rules.isCircular();
        const minValue = rules.getMinValue();
        const maxValue = rules.getMaxValue();

        // Assert
        closeTo(levelOneStep, 1.0, EPS);
        closeTo(levelTwoStep, 5.0, EPS);
        closeTo(levelThreeStep, 15.0, EPS);
        expect(isCircular).toBe(true);
        closeTo(minValue, 0.0, EPS);
        closeTo(maxValue, 360.0, EPS);
    });

    it("given_noRestrictions_when_stepApplied_then_justAddsTheStep", () => {
        // 1. Arrange
        let rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        // Action
        const stepped = rules.applyStep(0.3333, 10.0);

        // Assert
        closeTo(stepped, 10.3333, EPS);
    });

    it("given_gridRestriction_when_stepApplied_then_roundsToTheNearestGridMultiple", () => {
        // 1. Arrange
        let rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        rules.setGridRestrictionEnabled(true);
        rules.setGridSize(1.0);

        // Action
        const firstStepped = rules.applyStep(0.3333, 10.0);
        const secondStepped = rules.applyStep(0.6, 10.0);

        // Assert
        // 0.3333 + 10 = 10.3333, rounded to the nearest integer
        closeTo(firstStepped, 10.0, EPS);
        // 0.6 + 10 = 10.6, rounds up to 11
        closeTo(secondStepped, 11.0, EPS);
    });

    it("given_circularRange_when_stepGoesPastTheMax_then_wrapsAroundToTheMin", () => {
        // 1. Arrange
        let rules = new InputGizmoValueChangeRules(1.0, 5.0, 15.0, 0.0, 360.0);

        // Action
        const stepped = rules.applyStep(355.0, 15.0);

        // Assert
        // 355 + 15 = 370, wrapped into [0, 360)
        closeTo(stepped, 10.0, EPS);
    });

    it("given_circularRange_when_stepGoesBelowTheMin_then_wrapsAroundToTheMax", () => {
        // 1. Arrange
        let rules = new InputGizmoValueChangeRules(1.0, 5.0, 15.0, 0.0, 360.0);

        // Action
        const stepped = rules.applyStep(5.0, -15.0);

        // Assert
        // 5 - 15 = -10, wrapped into [0, 360)
        closeTo(stepped, 350.0, EPS);
    });

    it("given_nonPositiveGridSize_when_set_then_isIgnored", () => {
        // 1. Arrange
        let rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        rules.setGridRestrictionEnabled(true);

        rules.setGridSize(-1.0);
        rules.setGridSize(0.0);

        // Action
        const stepped = rules.applyStep(0.6, 10.0);

        // Assert
        // The default grid size (1.0) is kept
        closeTo(stepped, 11.0, EPS);
    });
});
