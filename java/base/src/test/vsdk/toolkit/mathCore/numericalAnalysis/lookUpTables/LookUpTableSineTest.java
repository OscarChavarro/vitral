package vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class LookUpTableSineTest
{
    /// Largest change of the sine along one of the 1000 steps of the turn
    private static final Offset<Double> STEP = Offset.offset(2.0 * Math.PI / 1000.0);

    @Test
    void given_fractionOfTurn_when_eval_then_itIsTheSineWithinOneTableStep()
    {
        // 1. Arrange
        final LookUpTableSine table = new LookUpTableSine();

        for ( int i = 0; i < 997; i++ ) {
            final double fraction = i / 997.0;

            // Action
            final double value = table.eval(fraction);

            // Assert
            assertThat(value).isCloseTo(Math.sin(2.0 * Math.PI * fraction), STEP);
        }
    }

    @Test
    void given_fractionOutsideTheTurn_when_eval_then_theEndsOfTheTableAreUsed()
    {
        // 1. Arrange
        final LookUpTableSine table = new LookUpTableSine();

        // Action
        final double before = table.eval(-0.25);
        final double after = table.eval(1.25);

        // Assert
        assertThat(before).isEqualTo(0.0);
        assertThat(after).isCloseTo(0.0, STEP);
        assertThat(after).isNegative();
    }

    /**
    With two decimals PI is 3.14: half a turn is not exactly PI and the sine
    there is sin(3.14) instead of zero.
    */
    @Test
    void given_approximationOfPi_when_eval_then_theRoundedConstantIsUsed()
    {
        // 1. Arrange
        final LookUpTableSine table = new LookUpTableSine(2);

        // Action
        final double half = table.eval(0.5);
        final double quarter = table.eval(0.25);

        // Assert
        assertThat(half).isCloseTo(Math.sin(3.14), Offset.offset(1.0e-12));
        assertThat(quarter).isCloseTo(Math.sin(1.57), Offset.offset(1.0e-12));
    }
}
