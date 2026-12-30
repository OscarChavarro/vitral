#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableSine.h"

/// Largest change of the sine along one of the 1000 steps of the turn
const double STEP = 2.0 * M_PI / 1000.0;

TEST(LookUpTableSineTest, given_fractionOfTurn_when_eval_then_itIsTheSineWithinOneTableStep) {
    // 1. Arrange
    const LookUpTableSine table = LookUpTableSine();

    for ( int i = 0; i < 997; i++ ) {
        const double fraction = i / 997.0;

        // Action
        const double value = table.eval(fraction);

        // Assert
        EXPECT_NEAR(value, std::sin(2.0 * M_PI * fraction), STEP);
    }
}

TEST(LookUpTableSineTest, given_fractionOutsideTheTurn_when_eval_then_theEndsOfTheTableAreUsed) {
    // 1. Arrange
    const LookUpTableSine table = LookUpTableSine();

    // Action
    const double before = table.eval(-0.25);
    const double after = table.eval(1.25);

    // Assert
    EXPECT_EQ(before, 0.0);
    EXPECT_NEAR(after, 0.0, STEP);
    EXPECT_LT(after, 0);
}

/**
With two decimals PI is 3.14: half a turn is not exactly PI and the sine
there is sin(3.14) instead of zero.
*/
TEST(LookUpTableSineTest, given_approximationOfPi_when_eval_then_theRoundedConstantIsUsed) {
    // 1. Arrange
    const LookUpTableSine table = LookUpTableSine(2);

    // Action
    const double half = table.eval(0.5);
    const double quarter = table.eval(0.25);

    // Assert
    EXPECT_NEAR(half, std::sin(3.14), 1.0e-12);
    EXPECT_NEAR(quarter, std::sin(1.57), 1.0e-12);
}
