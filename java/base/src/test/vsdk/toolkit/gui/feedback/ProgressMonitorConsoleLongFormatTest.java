package vsdk.toolkit.gui.feedback;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
One dot per update, in groups of 10 and lines of 50; each complete line ends
with the advance.
*/
class ProgressMonitorConsoleLongFormatTest
{
    private static final String GROUP = ".......... ";

    @Test
    void given_moreThanOneLineOfUpdates_when_completed_then_linesAndEndAreAligned()
    {
        // 1. Arrange
        final ProgressMonitorConsoleLongFormat monitor = new ProgressMonitorConsoleLongFormat();

        // Action
        final String output = ConsoleCapture.outputOf(() -> {
            monitor.begin();
            for ( int i = 1; i <= 62; i++ ) {
                monitor.update(0, 80, i);
            }
            monitor.end();
        });

        // Assert
        final String[] lines = output.split("\n");
        assertThat(lines).hasSize(2);
        assertThat(lines[0]).isEqualTo("    " + GROUP.repeat(5) + " - [62.50% of 80]");
        assertThat(lines[1]).startsWith("    " + GROUP + ".. ")
            .endsWith(" - [100% / Operation finished!] ");
        assertThat(lines[1].indexOf(" - [")).isEqualTo(lines[0].indexOf(" - ["));
        assertThat(output).endsWith("\n");
    }

    @Test
    void given_updates_when_getCurrentPercent_then_itFollowsTheRange()
    {
        // 1. Arrange
        final ProgressMonitorConsoleLongFormat monitor = new ProgressMonitorConsoleLongFormat();
        final double[] percents = new double[4];

        // Action
        ConsoleCapture.outputOf(() -> {
            monitor.begin();
            percents[0] = monitor.getCurrentPercent();
            monitor.update(10, 20, 12.5);
            percents[1] = monitor.getCurrentPercent();
            monitor.update(20, 20, 20);
            percents[2] = monitor.getCurrentPercent();
            monitor.end();
            percents[3] = monitor.getCurrentPercent();
        });

        // Assert
        // The update with an empty range is ignored
        assertThat(percents).containsExactly(0, 25, 25, 100);
    }
}
