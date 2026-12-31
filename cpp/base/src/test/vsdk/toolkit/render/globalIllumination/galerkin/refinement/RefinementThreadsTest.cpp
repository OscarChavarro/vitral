#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"

namespace {

/**
Shares a range among the workers of `threads`, and says whether each element
was in one block, no block was too long, and no worker had two at the same time
*/
bool
areBlocksRight(RefinementThreads &threads, long int size, long int blockSize)
{
    java::AtomicInteger *seen = new java::AtomicInteger[size + 1];
    java::AtomicInteger *busy = new java::AtomicInteger[threads.getNumberOfThreads()];
    java::AtomicInteger errors(0);
    threads.forBlocks(size, blockSize, [&](int worker, long int first, long int end) {
        if ( worker < 0 || worker >= threads.getNumberOfThreads() || end <= first || end - first > blockSize ) {
            errors.incrementAndGet();
            return;
        }
        if ( busy[worker].incrementAndGet() != 1 ) {
            errors.incrementAndGet();
        }
        for ( long int i = first; i < end; i++ ) {
            seen[i].incrementAndGet();
        }
        busy[worker].decrementAndGet();
    });
    bool right = errors.get() == 0;
    for ( long int i = 0; i < size; i++ ) {
        right = right && seen[i].get() == 1;
    }
    delete[] seen;
    delete[] busy;
    return right;
}

} // namespace

TEST(RefinementThreadsTest, theBlocksCoverTheRangeOnce) {
    // Arrange
    RefinementThreads threads(6);

    // Act / Assert
    EXPECT_EQ(6, threads.getNumberOfThreads());
    EXPECT_TRUE(areBlocksRight(threads, 0, 10));
    EXPECT_TRUE(areBlocksRight(threads, 7, 10));
    EXPECT_TRUE(areBlocksRight(threads, 10, 10));
    EXPECT_TRUE(areBlocksRight(threads, 10001, 10));
    EXPECT_TRUE(areBlocksRight(threads, 5000, 1));
}

TEST(RefinementThreadsTest, thereIsAtLeastTheCallingThread) {
    // Arrange
    RefinementThreads threads(0);

    // Act / Assert
    EXPECT_EQ(1, threads.getNumberOfThreads());
    EXPECT_TRUE(areBlocksRight(threads, 100, 3));
}
