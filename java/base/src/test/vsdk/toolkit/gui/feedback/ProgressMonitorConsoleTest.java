package vsdk.toolkit.gui.feedback;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;
import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The bar has one mark for each 2 % of advance; the marks nearest to 25, 50 and
75 % are replaced by the number.
*/
class ProgressMonitorConsoleTest
{
    private static final String FULL_BAR =
        "[ 0% " + "-".repeat(11) + " 25% " + "-".repeat(12) + " 50% " +
        "-".repeat(11) + " 75% " + "-".repeat(12) + " 100% ]\n";

    @ParameterizedTest
    @ValueSource(ints = {1, 7, 100, 1000})
    void given_anyNumberOfSteps_when_completed_then_theSameBarIsPrinted(int steps)
    {
        // 1. Arrange
        final ProgressMonitorConsole monitor = new ProgressMonitorConsole();

        // Action
        final String output = ConsoleCapture.outputOf(() -> {
            monitor.begin();
            for ( int i = 0; i <= steps; i++ ) {
                monitor.update(-5, -5 + steps, -5 + i);
            }
            monitor.end();
        });

        // Assert
        assertThat(output).isEqualTo(FULL_BAR);
    }

    @ParameterizedTest
    @CsvSource({"0, 10, 0", "10, 20, 12.5", "0, 1, 0.5", "-1, 1, 0.6"})
    void given_partialAdvance_when_getCurrentPercent_then_itIsKnownWithinOneMark(
        double minimum, double maximum, double current)
    {
        // 1. Arrange
        final ProgressMonitorConsole monitor = new ProgressMonitorConsole();
        final double expected = 100 * (current - minimum) / (maximum - minimum);

        // Action
        ConsoleCapture.outputOf(() -> {
            monitor.begin();
            monitor.update(minimum, maximum, current);
        });

        // Assert
        assertThat(monitor.getCurrentPercent()).isCloseTo(expected, within(2.0));
    }

    @Test
    void given_emptyRange_when_update_then_nothingIsPrinted()
    {
        // 1. Arrange
        final ProgressMonitorConsole monitor = new ProgressMonitorConsole();

        // Action
        final String output = ConsoleCapture.outputOf(() -> monitor.update(3, 3, 3));

        // Assert
        assertThat(output).isEmpty();
        assertThat(monitor.getCurrentPercent()).isZero();
    }

    @Test
    void given_usedMonitor_when_begin_then_itStartsAgain()
    {
        // 1. Arrange
        final ProgressMonitorConsole monitor = new ProgressMonitorConsole();
        final Runnable operation = () -> {
            monitor.begin();
            monitor.update(0, 1, 1);
            monitor.end();
        };
        ConsoleCapture.outputOf(operation);

        // Action
        final String secondOutput = ConsoleCapture.outputOf(operation);

        // Assert
        assertThat(secondOutput).isEqualTo(FULL_BAR);
    }
}
