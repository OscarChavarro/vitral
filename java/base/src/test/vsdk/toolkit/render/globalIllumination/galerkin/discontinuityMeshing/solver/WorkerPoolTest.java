package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.util.concurrent.atomic.AtomicLong;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The pool runs a task once on every worker, and the memory guard trips once.
*/
class WorkerPoolTest {
    private static final class CountingTask implements WorkerPool.Task {
        private final AtomicLong calls = new AtomicLong(0);
        private final AtomicLong workers = new AtomicLong(0);
        @Override
        public void work(int worker) {
            calls.getAndAdd(1);
            workers.getAndAdd(1L << (8 * worker));
        }
    }

    @Test
    void everyWorkerRunsEveryTaskOnce() {
        // Arrange
        WorkerPool pool = new WorkerPool(4);
        CountingTask task = new CountingTask();

        // Act
        for ( int i = 0; i < 100; i++ ) {
            pool.run(task);
        }

        // Assert: 100 calls in the byte of each worker
        expectEq(4, pool.getNumberOfWorkers());
        expectTrue(task.calls.get() == 400);
        expectTrue(task.workers.get() == 0x64646464);
        pool.destroy();
    }

    @Test
    void aPoolHasAtLeastTheCallingThread() {
        // Arrange
        WorkerPool pool = new WorkerPool(0);
        CountingTask task = new CountingTask();

        // Act
        pool.run(task);

        // Assert
        expectEq(1, pool.getNumberOfWorkers());
        expectTrue(task.calls.get() == 1);
        pool.destroy();
    }

    @Test
    void theMemoryGuardTripsOverItsLimitOnly() {
        // Arrange: no process fits in one byte, and none has no limit
        MemoryGuard small = new MemoryGuard(1);
        MemoryGuard large = new MemoryGuard(1L << 62);
        MemoryGuard unlimited = new MemoryGuard(0);

        // Act / Assert
        expectFalse(small.isTripped());
        expectTrue(small.check());
        expectTrue(small.isTripped());
        expectTrue(small.getTrippedBytes() > 1);
        expectTrue(small.check());
        expectTrue(small.checkNow());
        expectTrue(small.getLimitBytes() == 1);
        expectFalse(large.checkNow());
        expectFalse(large.check());
        expectFalse(large.check());
        expectTrue(large.getTrippedBytes() == 0);
        expectFalse(unlimited.check());
        expectFalse(unlimited.checkNow());
        expectTrue(MemoryGuard.physicalBytes() > MemoryGuard.residentBytes());
    }
}
