package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the step levels, grid restriction and circular range of
`InputGizmoValueChangeRules`.
 */
class InputGizmoValueChangeRulesTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_translationRules_when_asked_then_hasTheExpectedLevelsAndNoRestrictions()
    {
        // Action
        InputGizmoValueChangeRules rules = InputGizmoValueChangeRules.forTranslation();

        // Assert
        assertThat(rules.getLevelOneStep()).isCloseTo(0.1, offset(EPS));
        assertThat(rules.getLevelTwoStep()).isCloseTo(1.0, offset(EPS));
        assertThat(rules.getLevelThreeStep()).isCloseTo(5.0, offset(EPS));
        assertThat(rules.isGridRestrictionEnabled()).isFalse();
        assertThat(rules.isCircular()).isFalse();
    }

    @Test
    void given_rotationRules_when_asked_then_hasTheExpectedLevelsAndIsCircular()
    {
        // Action
        InputGizmoValueChangeRules rules = InputGizmoValueChangeRules.forRotation();

        // Assert
        assertThat(rules.getLevelOneStep()).isCloseTo(1.0, offset(EPS));
        assertThat(rules.getLevelTwoStep()).isCloseTo(5.0, offset(EPS));
        assertThat(rules.getLevelThreeStep()).isCloseTo(15.0, offset(EPS));
        assertThat(rules.isCircular()).isTrue();
        assertThat(rules.getMinValue()).isCloseTo(0.0, offset(EPS));
        assertThat(rules.getMaxValue()).isCloseTo(360.0, offset(EPS));
    }

    @Test
    void given_noRestrictions_when_stepApplied_then_justAddsTheStep()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        // Action
        double steppedValue = rules.applyStep(0.3333, 10.0);

        // Assert
        assertThat(steppedValue).isCloseTo(10.3333, offset(EPS));
    }

    @Test
    void given_gridRestriction_when_stepApplied_then_roundsToTheNearestGridMultiple()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        rules.setGridRestrictionEnabled(true);
        rules.setGridSize(1.0);

        // Action
        double firstSteppedValue = rules.applyStep(0.3333, 10.0);
        double secondSteppedValue = rules.applyStep(0.6, 10.0);

        // Assert
        // 0.3333 + 10 = 10.3333, rounded to the nearest integer
        assertThat(firstSteppedValue).isCloseTo(10.0, offset(EPS));
        // 0.6 + 10 = 10.6, rounds up to 11
        assertThat(secondSteppedValue).isCloseTo(11.0, offset(EPS));
    }

    @Test
    void given_circularRange_when_stepGoesPastTheMax_then_wrapsAroundToTheMin()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(1.0, 5.0, 15.0, 0.0, 360.0);

        // Action
        double steppedValue = rules.applyStep(355.0, 15.0);

        // Assert
        // 355 + 15 = 370, wrapped into [0, 360)
        assertThat(steppedValue).isCloseTo(10.0, offset(EPS));
    }

    @Test
    void given_circularRange_when_stepGoesBelowTheMin_then_wrapsAroundToTheMax()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(1.0, 5.0, 15.0, 0.0, 360.0);

        // Action
        double steppedValue = rules.applyStep(5.0, -15.0);

        // Assert
        // 5 - 15 = -10, wrapped into [0, 360)
        assertThat(steppedValue).isCloseTo(350.0, offset(EPS));
    }

    @Test
    void given_nonPositiveGridSize_when_set_then_isIgnored()
    {
        // 1. Arrange
        InputGizmoValueChangeRules rules = new InputGizmoValueChangeRules(0.1, 1.0, 5.0);

        rules.setGridRestrictionEnabled(true);

        // Action
        rules.setGridSize(-1.0);
        rules.setGridSize(0.0);

        // Assert
        // The default grid size (1.0) is kept
        assertThat(rules.applyStep(0.6, 10.0)).isCloseTo(11.0, offset(EPS));
    }
}
