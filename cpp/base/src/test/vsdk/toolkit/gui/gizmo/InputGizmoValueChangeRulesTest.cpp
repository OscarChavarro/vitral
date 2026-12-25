#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.h"

/**
Exercises the step levels, grid restriction and circular range of
`InputGizmoValueChangeRules`.

C++ counterpart of Java's `InputGizmoValueChangeRulesTest`.
*/

namespace {

const double EPS = 1.0e-9;

} // namespace

TEST(InputGizmoValueChangeRulesTest, given_translationRules_when_asked_then_hasTheExpectedLevelsAndNoRestrictions)
{
    // Action
    InputGizmoValueChangeRules rules = InputGizmoValueChangeRules::forTranslation();

    // Assert
    EXPECT_NEAR(rules.getLevelOneStep(), 0.1, EPS);
    EXPECT_NEAR(rules.getLevelTwoStep(), 1.0, EPS);
    EXPECT_NEAR(rules.getLevelThreeStep(), 5.0, EPS);
    EXPECT_FALSE(rules.isGridRestrictionEnabled());
    EXPECT_FALSE(rules.isCircular());
}

TEST(InputGizmoValueChangeRulesTest, given_rotationRules_when_asked_then_hasTheExpectedLevelsAndIsCircular)
{
    // Action
    InputGizmoValueChangeRules rules = InputGizmoValueChangeRules::forRotation();

    // Assert
    EXPECT_NEAR(rules.getLevelOneStep(), 1.0, EPS);
    EXPECT_NEAR(rules.getLevelTwoStep(), 5.0, EPS);
    EXPECT_NEAR(rules.getLevelThreeStep(), 15.0, EPS);
    EXPECT_TRUE(rules.isCircular());
    EXPECT_NEAR(rules.getMinValue(), 0.0, EPS);
    EXPECT_NEAR(rules.getMaxValue(), 360.0, EPS);
}

TEST(InputGizmoValueChangeRulesTest, given_noRestrictions_when_stepApplied_then_justAddsTheStep)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(0.1, 1.0, 5.0);

    // Action
    double steppedValue = rules.applyStep(0.3333, 10.0);

    // Assert
    EXPECT_NEAR(steppedValue, 10.3333, EPS);
}

TEST(InputGizmoValueChangeRulesTest, given_gridRestriction_when_stepApplied_then_roundsToTheNearestGridMultiple)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(0.1, 1.0, 5.0);

    rules.setGridRestrictionEnabled(true);
    rules.setGridSize(1.0);

    // Action
    double firstSteppedValue = rules.applyStep(0.3333, 10.0);
    double secondSteppedValue = rules.applyStep(0.6, 10.0);

    // Assert
    // 0.3333 + 10 = 10.3333, rounded to the nearest integer
    EXPECT_NEAR(firstSteppedValue, 10.0, EPS);
    // 0.6 + 10 = 10.6, rounds up to 11
    EXPECT_NEAR(secondSteppedValue, 11.0, EPS);
}

TEST(InputGizmoValueChangeRulesTest, given_circularRange_when_stepGoesPastTheMax_then_wrapsAroundToTheMin)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(1.0, 5.0, 15.0, 0.0, 360.0);

    // Action
    double steppedValue = rules.applyStep(355.0, 15.0);

    // Assert
    // 355 + 15 = 370, wrapped into [0, 360)
    EXPECT_NEAR(steppedValue, 10.0, EPS);
}

TEST(InputGizmoValueChangeRulesTest, given_circularRange_when_stepGoesBelowTheMin_then_wrapsAroundToTheMax)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(1.0, 5.0, 15.0, 0.0, 360.0);

    // Action
    double steppedValue = rules.applyStep(5.0, -15.0);

    // Assert
    // 5 - 15 = -10, wrapped into [0, 360)
    EXPECT_NEAR(steppedValue, 350.0, EPS);
}

TEST(InputGizmoValueChangeRulesTest, given_nonPositiveGridSize_when_set_then_isIgnored)
{
    // 1. Arrange
    InputGizmoValueChangeRules rules(0.1, 1.0, 5.0);

    rules.setGridRestrictionEnabled(true);

    // Action
    rules.setGridSize(-1.0);
    rules.setGridSize(0.0);

    // Assert
    // The default grid size (1.0) is kept
    EXPECT_NEAR(rules.applyStep(0.6, 10.0), 11.0, EPS);
}
