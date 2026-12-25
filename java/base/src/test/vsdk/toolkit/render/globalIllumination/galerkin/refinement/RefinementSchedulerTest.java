package vsdk.toolkit.render.globalIllumination.galerkin.refinement;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
How the workers of a parallel iteration share the interactions: every item
once, forked tasks after the items, and nothing more after a failure.
*/
class RefinementSchedulerTest {
    private static RefinementScheduler schedulerOf(int numberOfItems) {
        ArrayList<RefinementTask> items = new ArrayList<RefinementTask>();
        for ( int i = 0; i < numberOfItems; i++ ) {
            items.add(new RefinementTask(null));
        }
        return new RefinementScheduler(items, 2, 1);
    }

    /** Takes a chunk; returns first * 100 + end, or -1 without more items */
    private static int chunkOf(RefinementScheduler scheduler) {
        long[] range = {0, 0};
        return scheduler.takeItems(range) ? (int)(range[0] * 100 + range[1]) : -1;
    }

    @Test
    void theItemsAreHandedOutOnceAndThenTheForkedTasks() {
        // Arrange
        RefinementScheduler scheduler = schedulerOf(3);
        RefinementTask task = new RefinementTask(null, null, null);

        // Act / Assert
        expectFalse(scheduler.wantsMoreTasks());
        expectEq(2, chunkOf(scheduler));
        expectEq(203, chunkOf(scheduler));
        expectEq(-1, chunkOf(scheduler));
        expectTrue(scheduler.wantsMoreTasks());
        expectTrue(scheduler.fork(task) == 0);
        expectFalse(scheduler.wantsMoreTasks());
        expectTrue(scheduler.getForked(0) == task);
        expectTrue(scheduler.takeForked() == task);
        scheduler.done();
        expectTrue(scheduler.takeForked() == null);
        expectFalse(scheduler.hasFailed());
    }

    @Test
    void aFailureStopsTheOtherWorkers() {
        // Arrange: a worker runs the first chunk, and a forked task waits
        RefinementScheduler scheduler = schedulerOf(6);
        expectEq(2, chunkOf(scheduler));
        scheduler.startItems();
        scheduler.fork(new RefinementTask(null, null, null));

        // Act
        scheduler.fail();

        // Assert
        expectTrue(scheduler.hasFailed());
        expectEq(-1, chunkOf(scheduler));
        expectTrue(scheduler.takeForked() == null);
    }
}
