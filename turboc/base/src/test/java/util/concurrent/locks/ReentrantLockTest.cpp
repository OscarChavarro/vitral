#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

TEST(ReentrantLockTest, NewConditionSignalsUnderTheLock)
{
    // 1. Arrange
    ReentrantLock lock;

    // Action / Assert
    // The test passes when the sequence ends without blocking
    Condition *condition = lock.newCondition();
    lock.lock();
    condition->signalAll();
    condition->signal();
    lock.unlock();
    delete condition;
}

TEST(ReentrantLockTest, given_aConditionWithoutSignal_when_awaitedForATime_then_theTimeEnds)
{
    // 1. Arrange
    ReentrantLock lock;
    Condition *condition = lock.newCondition();
    long long left = VSDK_LL(20000000);

    // Action
    lock.lock();
    while ( left > 0 ) {
        left = condition->awaitNanos(left);
    }
    lock.unlock();

    // Assert
    EXPECT_LE(left, 0);
    delete condition;
}

VITRAL_TEST_MAIN()
