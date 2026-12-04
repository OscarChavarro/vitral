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

VITRAL_TEST_MAIN()
