package vsdk.toolkit.gui.feedback.parallel;

import java.util.concurrent.ConcurrentLinkedQueue;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.feedback.ConsoleCapture;

import static org.assertj.core.api.Assertions.assertThat;

/**
The consumer is run in the thread of the test, with the events already in the
queue, so it never has to wait for them.
*/
class ParallelProgressMonitorConsumerTest
{
    @Test
    void given_eventsOfTwoProducers_when_run_then_theyAreReportedAsOneOperation()
    {
        // 1. Arrange
        final ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue =
            new ConcurrentLinkedQueue<ParallelProgressMonitorEvent>();
        final ParallelProgressMonitorProducer first = new ParallelProgressMonitorProducer(queue);
        final ParallelProgressMonitorProducer second = new ParallelProgressMonitorProducer(queue);
        first.init(40);
        second.init(160);
        for ( int i = 0; i < 25; i++ ) {
            first.update(0, 40, i);
            second.update(0, 160, i);
        }
        first.finish();
        // Events that were still in the queue when the end was announced
        second.update(0, 160, 25);

        // Action
        final String output =
            ConsoleCapture.outputOf(new ParallelProgressMonitorConsumer(queue));

        // Assert
        assertThat(queue).isEmpty();
        assertThat(output.chars().filter(c -> c == '.').count()).isEqualTo(51L + 1L);
        assertThat(output).contains(" - [25.00% of 200]\n")
            .endsWith(" - [100% / Operation finished!] \n");
    }

    @Test
    void given_interruptedThread_when_run_then_itEndsAndKeepsTheInterruption()
    {
        // 1. Arrange
        final ParallelProgressMonitorConsumer consumer = new ParallelProgressMonitorConsumer(
            new ConcurrentLinkedQueue<ParallelProgressMonitorEvent>());
        Thread.currentThread().interrupt();

        // Action
        final String output = ConsoleCapture.outputOf(consumer);
        final boolean isInterrupted = Thread.interrupted();

        // Assert
        assertThat(isInterrupted).isTrue();
        assertThat(output).doesNotContain("finished");
    }
}
