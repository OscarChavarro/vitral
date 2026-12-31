#include <memory>

#include <gtest/gtest.h>
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

TEST(ReentrantLockTest, NewConditionSignalsUnderTheLock)
{
    // 1. Arrange
    java::ReentrantLock lock;
    java::Condition *condition = lock.newCondition();

    // Action
    lock.lock();
    condition->signalAll();
    condition->signal();
    lock.unlock();
    delete condition;

    // Assert
    SUCCEED();
}

TEST(ReentrantLockTest, given_aConditionWithoutSignal_when_awaitedForATime_then_theTimeEnds)
{
    // 1. Arrange
    java::ReentrantLock lock;
    const std::unique_ptr<java::Condition> condition(lock.newCondition());
    long long left = 20000000LL;

    // Action
    lock.lock();
    while ( left > 0 ) {
        left = condition->awaitNanos(left);
    }
    lock.unlock();

    // Assert
    EXPECT_LE(left, 0);
}

TEST(ReentrantLockTest, given_noTime_when_awaitNanos_then_itEndsAtOnce)
{
    java::ReentrantLock lock;
    const std::unique_ptr<java::Condition> condition(lock.newCondition());
    lock.lock();
    EXPECT_LE(condition->awaitNanos(0), 0);
    EXPECT_LE(condition->awaitNanos(-5), 0);
    lock.unlock();
}
