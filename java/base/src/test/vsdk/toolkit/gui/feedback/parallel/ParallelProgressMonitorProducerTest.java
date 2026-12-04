package vsdk.toolkit.gui.feedback.parallel;

import java.util.concurrent.ConcurrentLinkedQueue;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class ParallelProgressMonitorProducerTest
{
    @Test
    void given_operation_when_reported_then_queueHasItsEventsInOrder()
    {
        // 1. Arrange
        final ConcurrentLinkedQueue<ParallelProgressMonitorEvent> queue =
            new ConcurrentLinkedQueue<ParallelProgressMonitorEvent>();
        final ParallelProgressMonitorProducer producer =
            new ParallelProgressMonitorProducer(queue);

        // Action
        producer.init(4);
        producer.begin();
        producer.update(0, 4, 1);
        producer.end();
        producer.finish();

        // Assert
        assertThat(queue).extracting(ParallelProgressMonitorEvent::getCommandType)
            .containsExactly(ParallelProgressMonitorCommand.INIT,
                ParallelProgressMonitorCommand.PROCESS_NEXT_ELEMENT,
                ParallelProgressMonitorCommand.FINISH);
        assertThat(queue.peek().getNumberOfElementsToProcess()).isEqualTo(4L);
    }

    @Test
    void given_updatesInAnyOrder_when_getCurrentPercent_then_elementsAreCounted()
    {
        // 1. Arrange
        final ParallelProgressMonitorProducer producer = new ParallelProgressMonitorProducer(
            new ConcurrentLinkedQueue<ParallelProgressMonitorEvent>());
        final double beforeInit = producer.getCurrentPercent();

        // Action
        producer.init(4);
        producer.update(0, 4, 4);
        producer.update(0, 4, 1);
        producer.update(0, 4, 2);
        final double afterThree = producer.getCurrentPercent();
        producer.init(8);
        final double afterNewInit = producer.getCurrentPercent();

        // Assert
        assertThat(beforeInit).isZero();
        assertThat(afterThree).isEqualTo(75.0);
        assertThat(afterNewInit).isZero();
    }
}
