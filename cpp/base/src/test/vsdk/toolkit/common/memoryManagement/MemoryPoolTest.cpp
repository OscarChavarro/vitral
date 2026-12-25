#include <gtest/gtest.h>

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"

// The C++ pool gives consecutive elements of its blocks, without constructing
// them; the cases of the Java test about its supplier of objects do not apply.

TEST(MemoryPoolTest, given_expandedPool_when_everythingIsBorrowed_then_itemsAreDistinctAndNoneIsCreatedOnDemand) {
    // 1. Arrange
    MemoryPool<int> pool;

    // Action
    const bool isExpanded = pool.expand(2);
    const int *first = pool.allocate(1);
    const int *second = pool.allocate(1);
    const int *exhausted = pool.allocate(1);

    // Assert
    EXPECT_TRUE(isExpanded);
    ASSERT_NE(nullptr, first);
    EXPECT_EQ(first + 1, second);
    EXPECT_EQ(nullptr, exhausted);
}

TEST(MemoryPoolTest, given_borrowedItems_when_freed_then_theyAreReturnedInStackOrder) {
    // 1. Arrange
    MemoryPool<int> pool;
    pool.expand(3);
    pool.allocate(1);
    const int *second = pool.allocate(1);
    const int *third = pool.allocate(1);

    // Action
    pool.free(1);
    const int *afterOneFree = pool.allocate(1);
    pool.free(1);
    pool.free(1);
    const int *afterTwoFrees = pool.allocate(1);

    // Assert
    EXPECT_EQ(third, afterOneFree);
    EXPECT_EQ(second, afterTwoFrees);
}

TEST(MemoryPoolTest, given_borrowedItems_when_cleared_then_allOfThemAreAvailableAgain) {
    // 1. Arrange
    MemoryPool<int> pool;
    pool.expand(2);
    const int *first = pool.allocate(1);
    const int *second = pool.allocate(1);

    // Action
    pool.clear();

    // Assert
    EXPECT_EQ(first, pool.allocate(1));
    EXPECT_EQ(second, pool.allocate(1));
    EXPECT_EQ(nullptr, pool.allocate(1));
}

TEST(MemoryPoolTest, given_nothingBorrowed_when_freed_then_theCapacityDoesNotGrow) {
    // 1. Arrange
    MemoryPool<int> pool;
    pool.expand(1);

    // Action
    pool.free(1);

    // Assert
    EXPECT_NE(nullptr, pool.allocate(1));
    EXPECT_EQ(nullptr, pool.allocate(1));
}

TEST(MemoryPoolTest, given_nonPositiveAmount_when_used_then_thePoolDoesNotChange) {
    for ( const int amount : {0, -1} ) {
        // 1. Arrange
        MemoryPool<int> pool;
        pool.expand(1);
        const int *item = pool.allocate(1);

        // Action
        pool.free(amount);
        const bool isExpanded = pool.expand(amount);
        const int *nothing = pool.allocate(amount);
        pool.free(1);

        // Assert
        EXPECT_TRUE(isExpanded);
        EXPECT_EQ(nullptr, nothing);
        EXPECT_EQ(item, pool.allocate(1));
    }
}

TEST(MemoryPoolTest, given_poolWithoutElements_when_used_then_nothingIsAllocatedNorFails) {
    // 1. Arrange
    MemoryPool<int> pool;

    // Action
    pool.init(0);
    pool.free(1);
    pool.clear();

    // Assert
    EXPECT_EQ(nullptr, pool.allocate(1));
}

/// C++ only: the size of the first block is given in bytes
TEST(MemoryPoolTest, given_sizeInBytes_when_initialized_then_onlyWholeElementsFit) {
    // 1. Arrange
    MemoryPool<double> pool;
    MemoryPool<double> small;

    // Action
    pool.init(3 * static_cast<long>(sizeof(double)) + 1);
    pool.init(100 * static_cast<long>(sizeof(double)));
    small.init(1);

    // Assert
    EXPECT_EQ(nullptr, pool.allocate(4));
    EXPECT_NE(nullptr, pool.allocate(3));
    EXPECT_EQ(nullptr, pool.allocate(1));
    EXPECT_NE(nullptr, small.allocate(1));
    EXPECT_EQ(nullptr, small.allocate(1));
}

/// C++ only: elements that are returned may be in several blocks
TEST(MemoryPoolTest, given_twoBlocks_when_freed_then_bothAreUsedAgain) {
    // 1. Arrange
    MemoryPool<int> pool;
    pool.expand(2);
    const int *first = pool.allocate(2);
    pool.expand(2);
    const int *second = pool.allocate(2);

    // Action
    pool.free(4);
    const int *firstAgain = pool.allocate(2);
    const int *secondAgain = pool.allocate(2);
    pool.free(100);
    const int *afterTooMany = pool.allocate(1);

    // Assert
    EXPECT_EQ(first, firstAgain);
    EXPECT_EQ(second, secondAgain);
    EXPECT_EQ(first, afterTooMany);
}
