#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorkspace.h"

/**
How the workers of a parallel iteration share the interactions: every item
once, forked tasks after the items, and nothing more after a failure.
*/
namespace {

RefinementScheduler *
schedulerOf(int numberOfItems) {
    java::ArrayList<RefinementTask *> *items = new java::ArrayList<RefinementTask *>();
    for ( int i = 0; i < numberOfItems; i++ ) {
        items->add(new RefinementTask(nullptr));
    }
    return new RefinementScheduler(items, 2, 1);
}

/** Takes a chunk; returns first * 100 + end, or -1 without more items */
int
chunkOf(RefinementScheduler *scheduler) {
    long int first = 0;
    long int end = 0;
    return scheduler->takeItems(&first, &end) ? static_cast<int>(first * 100 + end) : -1;
}

} // namespace

TEST(RefinementSchedulerTest, theItemsAreHandedOutOnceAndThenTheForkedTasks) {
    // Arrange
    RefinementScheduler *scheduler = schedulerOf(3);
    RefinementTask *task = new RefinementTask(nullptr, nullptr, nullptr);

    // Act / Assert
    EXPECT_FALSE(scheduler->wantsMoreTasks());
    EXPECT_EQ(2, chunkOf(scheduler));
    EXPECT_EQ(203, chunkOf(scheduler));
    EXPECT_EQ(-1, chunkOf(scheduler));
    EXPECT_TRUE(scheduler->wantsMoreTasks());
    EXPECT_TRUE(scheduler->fork(task) == 0);
    EXPECT_FALSE(scheduler->wantsMoreTasks());
    EXPECT_TRUE(scheduler->getForked(0) == task);
    EXPECT_TRUE(scheduler->takeForked() == task);
    scheduler->done();
    EXPECT_TRUE(scheduler->takeForked() == nullptr);
    EXPECT_FALSE(scheduler->hasFailed());
    delete scheduler;
}

TEST(RefinementSchedulerTest, aFailureStopsTheOtherWorkers) {
    // Arrange: a worker runs the first chunk, and a forked task waits
    RefinementScheduler *scheduler = schedulerOf(6);
    EXPECT_EQ(2, chunkOf(scheduler));
    scheduler->startItems();
    scheduler->fork(new RefinementTask(nullptr, nullptr, nullptr));

    // Act
    scheduler->fail();

    // Assert
    EXPECT_TRUE(scheduler->hasFailed());
    EXPECT_EQ(-1, chunkOf(scheduler));
    EXPECT_TRUE(scheduler->takeForked() == nullptr);
    delete scheduler;
}
