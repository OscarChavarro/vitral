package vsdk.toolkit.gui.feedback;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class ProgressMonitorInRamTest
{
    @Test
    void given_operation_when_monitored_then_percentFollowsTheRange()
    {
        // 1. Arrange
        final ProgressMonitor monitor = new ProgressMonitorInRam();
        final double[] percents = new double[5];

        // Action
        monitor.begin();
        percents[0] = monitor.getCurrentPercent();
        monitor.update(-10, 30, 20);
        percents[1] = monitor.getCurrentPercent();
        monitor.update(5, 5, 5);
        percents[2] = monitor.getCurrentPercent();
        monitor.end();
        percents[3] = monitor.getCurrentPercent();
        monitor.begin();
        percents[4] = monitor.getCurrentPercent();

        // Assert
        // The update with an empty range is ignored
        assertThat(percents).containsExactly(0, 75, 75, 100, 0);
    }
}
