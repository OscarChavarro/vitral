#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/MemoryGuard.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerPool.h"

/**
The pool runs a task once on every worker, and the memory guard trips once.
*/
namespace {

class CountingTask final : public WorkerPool::Task {
  public:
    java::AtomicLong calls;
    java::AtomicLong workers;
    CountingTask(): calls(0), workers(0) {}
    void work(int worker) final {
        calls.getAndAdd(1);
        workers.getAndAdd(1LL << (8 * worker));
    }
};

} // namespace

TEST(WorkerPoolTest, everyWorkerRunsEveryTaskOnce) {
    // Arrange
    WorkerPool pool(4);
    CountingTask task;

    // Act
    for ( int i = 0; i < 100; i++ ) {
        pool.run(&task);
    }

    // Assert: 100 calls in the byte of each worker
    EXPECT_EQ(4, pool.getNumberOfWorkers());
    EXPECT_TRUE(task.calls.get() == 400);
    EXPECT_TRUE(task.workers.get() == 0x64646464);
}

TEST(WorkerPoolTest, aPoolHasAtLeastTheCallingThread) {
    // Arrange
    WorkerPool pool(0);
    CountingTask task;

    // Act
    pool.run(&task);

    // Assert
    EXPECT_EQ(1, pool.getNumberOfWorkers());
    EXPECT_TRUE(task.calls.get() == 1);
}

TEST(WorkerPoolTest, theMemoryGuardTripsOverItsLimitOnly) {
    // Arrange: no process fits in one byte, and none has no limit
    MemoryGuard small(1);
    MemoryGuard large(1LL << 62);
    MemoryGuard unlimited(0);

    // Act / Assert
    EXPECT_FALSE(small.isTripped());
    EXPECT_TRUE(small.check());
    EXPECT_TRUE(small.isTripped());
    EXPECT_TRUE(small.getTrippedBytes() > 1);
    EXPECT_TRUE(small.check());
    EXPECT_TRUE(small.checkNow());
    EXPECT_TRUE(small.getLimitBytes() == 1);
    EXPECT_FALSE(large.checkNow());
    EXPECT_FALSE(large.check());
    EXPECT_FALSE(large.check());
    EXPECT_TRUE(large.getTrippedBytes() == 0);
    EXPECT_FALSE(unlimited.check());
    EXPECT_FALSE(unlimited.checkNow());
    EXPECT_TRUE(MemoryGuard::physicalBytes() > MemoryGuard::residentBytes());
}
