package vsdk.toolkit.gui.feedback.parallel;

import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.atomic.AtomicLong;

import vsdk.toolkit.gui.feedback.ProgressMonitor;

public class ParallelProgressMonitorProducer extends ProgressMonitor {
    /// BORROW: event queue of the caller, shared with the consumer; must outlive this producer.
    private final ConcurrentLinkedQueue<ParallelProgressMonitorEvent> sharedEventQueueRef;
    private final AtomicLong processedElements;
    private volatile long totalElements;

    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef` (see its owner).
    public ParallelProgressMonitorProducer(ConcurrentLinkedQueue<ParallelProgressMonitorEvent> sharedEventQueueRef) {
        this.sharedEventQueueRef = sharedEventQueueRef;
        this.processedElements = new AtomicLong(0);
        this.totalElements = 0;
    }

    public void init(long totalElementsToProcess) {
        totalElements = totalElementsToProcess;
        processedElements.set(0);
        sharedEventQueueRef.add(
            new ParallelProgressMonitorEvent(
                ParallelProgressMonitorCommand.INIT,
                totalElementsToProcess));
    }

    public void finish() {
        sharedEventQueueRef.add(
            new ParallelProgressMonitorEvent(
                ParallelProgressMonitorCommand.FINISH,
                0));
    }

    @Override
    public void begin() {
    }

    @Override
    public void end() {

    }

    @Override
    public void update(double minimumValue, double maximumValue, double currentValue) {
        processedElements.incrementAndGet();
        sharedEventQueueRef.add(
            new ParallelProgressMonitorEvent(
                ParallelProgressMonitorCommand.PROCESS_NEXT_ELEMENT,
                0));
    }

    @Override
    public double getCurrentPercent() {
        long total = totalElements;
        if ( total <= 0 ) {
            return 0;
        }
        return 100.0 * processedElements.get() / total;
    }
}
