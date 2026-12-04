package vsdk.toolkit.processing;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Nothing is assumed about how long the operations take, only their order.
*/
class StopWatchTest
{
    @Test
    void given_runningWatch_when_read_then_timeDoesNotDecrease()
    {
        // 1. Arrange
        final StopWatch watch = new StopWatch();
        watch.start();

        // Action
        final double first = watch.getElapsedRealTime();
        final double second = watch.getElapsedRealTime();
        watch.stop();
        final double last = watch.getElapsedRealTime();

        // Assert
        assertThat(first).isGreaterThanOrEqualTo(0.0);
        assertThat(second).isGreaterThanOrEqualTo(first);
        assertThat(last).isGreaterThanOrEqualTo(second);
    }

    @Test
    void given_stoppedWatch_when_readOrStoppedAgain_then_timeIsKept()
    {
        // 1. Arrange
        final StopWatch watch = new StopWatch();
        watch.start();
        watch.stop();
        final double elapsed = watch.getElapsedRealTime();

        // Action
        watch.stop();

        // Assert
        assertThat(watch.getElapsedRealTime()).isEqualTo(elapsed);
    }
}
