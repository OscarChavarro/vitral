package vsdk.toolkit.io;

import java.util.Queue;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

/**
The producer side of a concurrent queue of `PersistenceEvent`s: the thread
that runs a `MonitoredPersistenceElement` puts its events in the queue, and
another thread, such as a `SocketPersistenceEventReporter`, takes them out.

An unbounded queue (`ConcurrentLinkedQueue`) never makes the reader wait. A
bounded one (`ArrayBlockingQueue`) limits the memory: when it is full, the
`DROP_NEWEST` policy drops the event and counts it, and `BLOCK` makes the
reader wait for room.
*/
public class QueuePersistenceEventSink implements PersistenceEventSink
{
    /** What to do with an event when a bounded queue is full. */
    public enum Policy
    {
        DROP_NEWEST,
        BLOCK
    }

    private final Queue<PersistenceEvent> queue;
    private final Policy policy;
    private final AtomicLong droppedCount = new AtomicLong();

    /** An unbounded queue. */
    public QueuePersistenceEventSink()
    {
        this(new ConcurrentLinkedQueue<>(), Policy.DROP_NEWEST);
    }

    /** A bounded queue. */
    public QueuePersistenceEventSink(int capacity, Policy policy)
    {
        this(new ArrayBlockingQueue<>(capacity), policy);
    }

    /**
    @param queue a concurrent queue
    @param policy `BLOCK` needs a `BlockingQueue`
    */
    public QueuePersistenceEventSink(Queue<PersistenceEvent> queue,
        Policy policy)
    {
        if ( policy == Policy.BLOCK && !(queue instanceof BlockingQueue) ) {
            throw new IllegalArgumentException(
                "The BLOCK policy needs a BlockingQueue");
        }
        this.queue = queue;
        this.policy = policy;
    }

    /// OWN: `event`: ownership passes to `queue`; released here when it is dropped.
    @Override
    public void accept(PersistenceEvent event)
    {
        if ( policy == Policy.BLOCK ) {
            try {
                ((BlockingQueue<PersistenceEvent>)queue).put(event);
            }
            catch ( InterruptedException e ) {
                Thread.currentThread().interrupt();
                droppedCount.incrementAndGet();
            }
        }
        else if ( !queue.offer(event) ) {
            droppedCount.incrementAndGet();
        }
    }

    /** The next event, or null when the queue is empty. */
    /// OWN (return): event taken out of `queue`, or null; the caller holds it.
    public PersistenceEvent poll()
    {
        return queue.poll();
    }

    /**
    The next event, waiting for one up to the timeout.
    @return null when no event came in time
    */
    /// OWN (return): event taken out of `queue`, or null; the caller holds it.
    public PersistenceEvent poll(long timeout, TimeUnit unit)
        throws InterruptedException
    {
        if ( queue instanceof BlockingQueue<PersistenceEvent> blocking ) {
            return blocking.poll(timeout, unit);
        }
        long deadline = System.nanoTime() + unit.toNanos(timeout);
        /// OWN: taken out of `queue`; returned to the caller; may be null.
        PersistenceEvent event = queue.poll();
        while ( event == null && System.nanoTime() < deadline ) {
            Thread.sleep(1);
            event = queue.poll();
        }
        return event;
    }

    public boolean isEmpty()
    {
        return queue.isEmpty();
    }

    /** The events dropped because the queue was full. */
    public long getDroppedCount()
    {
        return droppedCount.get();
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
