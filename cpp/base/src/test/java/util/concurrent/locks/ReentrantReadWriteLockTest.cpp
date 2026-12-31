#include "java/util/concurrent/locks/ReentrantReadWriteLock.h"

#include <gtest/gtest.h>

#include "java/lang/IllegalMonitorStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/atomic/AtomicInteger.h"

namespace {

/** Result of a call in another thread. */
template <class F>
bool inOtherThread(F call)
{
    bool result = false;
    java::Runnable task = [&result, &call]() { result = call(); };
    java::Thread thread(&task);
    thread.start();
    thread.join();
    return result;
}

}

TEST(ReentrantReadWriteLockTest, SharesTheReadLock)
{
    java::ReentrantReadWriteLock lock;
    lock.readLock().lock();
    lock.readLock().lock();
    EXPECT_EQ(lock.getReadLockCount(), 2);
    EXPECT_TRUE(inOtherThread([&lock]() {
        const bool isTaken = lock.readLock().tryLock();
        lock.readLock().unlock();
        return isTaken;
    }));
    EXPECT_FALSE(inOtherThread([&lock]() { return lock.writeLock().tryLock(); }));
    lock.readLock().unlock();
    lock.readLock().unlock();
    EXPECT_EQ(lock.getReadLockCount(), 0);
}

TEST(ReentrantReadWriteLockTest, WriterEntersAgainAndExcludesTheOthers)
{
    java::ReentrantReadWriteLock lock;
    lock.writeLock().lock();
    lock.writeLock().lock();
    EXPECT_EQ(lock.getWriteHoldCount(), 2);
    EXPECT_TRUE(lock.isWriteLockedByCurrentThread());
    EXPECT_FALSE(inOtherThread([&lock]() { return lock.isWriteLockedByCurrentThread(); }));
    EXPECT_FALSE(inOtherThread([&lock]() { return lock.readLock().tryLock(); }));
    lock.writeLock().unlock();
    EXPECT_FALSE(inOtherThread([&lock]() { return lock.writeLock().tryLock(); }));
    lock.writeLock().unlock();
    EXPECT_FALSE(lock.isWriteLocked());
}

TEST(ReentrantReadWriteLockTest, WriterBecomesReader)
{
    java::ReentrantReadWriteLock lock;
    lock.writeLock().lock();
    lock.readLock().lock();
    lock.writeLock().unlock();
    EXPECT_TRUE(inOtherThread([&lock]() {
        const bool isTaken = lock.readLock().tryLock();
        lock.readLock().unlock();
        return isTaken;
    }));
    EXPECT_FALSE(inOtherThread([&lock]() { return lock.writeLock().tryLock(); }));
    lock.readLock().unlock();
}

TEST(ReentrantReadWriteLockTest, ReaderDoesNotBecomeWriter)
{
    java::ReentrantReadWriteLock lock;
    lock.readLock().lock();
    EXPECT_FALSE(lock.writeLock().tryLock());
    lock.readLock().unlock();
}

TEST(ReentrantReadWriteLockTest, ThrowsWhenTheLockIsNotHeld)
{
    java::ReentrantReadWriteLock lock;
    EXPECT_THROW(lock.readLock().unlock(), java::IllegalMonitorStateException);
    EXPECT_THROW(lock.writeLock().unlock(), java::IllegalMonitorStateException);
    lock.writeLock().lock();
    EXPECT_FALSE(inOtherThread([&lock]() {
        try {
            lock.writeLock().unlock();
        }
        catch ( const java::IllegalMonitorStateException& ) {
            return false;
        }
        return true;
    }));
    lock.writeLock().unlock();
}

TEST(ReentrantReadWriteLockTest, OnlyTheThreadThatHasTheReadLockReleasesIt)
{
    java::ReentrantReadWriteLock lock;
    java::ReentrantReadWriteLock another;
    lock.readLock().lock();
    lock.readLock().lock();
    another.readLock().lock();
    EXPECT_EQ(lock.getReadHoldCount(), 2);
    EXPECT_FALSE(inOtherThread([&lock]() {
        if ( lock.getReadHoldCount() != 0 ) {
            return true;
        }
        try {
            lock.readLock().unlock();
        }
        catch ( const java::IllegalMonitorStateException& ) {
            return false;
        }
        return true;
    }));
    EXPECT_EQ(lock.getReadLockCount(), 2);
    lock.readLock().unlock();
    lock.readLock().unlock();
    EXPECT_EQ(lock.getReadHoldCount(), 0);
    EXPECT_EQ(another.getReadHoldCount(), 1);
    EXPECT_THROW(lock.readLock().unlock(), java::IllegalMonitorStateException);
    another.readLock().unlock();
}

TEST(ReentrantReadWriteLockTest, KeepsTheDataWholeWithSeveralThreads)
{
    java::ReentrantReadWriteLock lock;
    java::AtomicBoolean isWrong;
    int first = 0;
    int second = 0;
    java::Runnable writer = [&]() {
        for ( int i = 0; i < 5000; i++ ) {
            lock.writeLock().lock();
            first++;
            second++;
            lock.writeLock().unlock();
        }
    };
    java::Runnable reader = [&]() {
        for ( int i = 0; i < 5000; i++ ) {
            lock.readLock().lock();
            if ( first != second ) {
                isWrong.set(true);
            }
            lock.readLock().unlock();
        }
    };
    java::Thread firstWriter(&writer);
    java::Thread secondWriter(&writer);
    java::Thread firstReader(&reader);
    java::Thread secondReader(&reader);
    java::Thread *threads[] = {&firstWriter, &firstReader, &secondWriter, &secondReader};
    for ( int i = 0; i < 4; i++ ) {
        threads[i]->start();
    }
    for ( int i = 0; i < 4; i++ ) {
        threads[i]->join();
    }
    EXPECT_FALSE(isWrong.get());
    EXPECT_EQ(first, 10000);
}

TEST(ReentrantReadWriteLockTest, given_theWriteLock_when_askingForItsHolds_then_theOnesOfTheThread)
{
    // Arrange
    java::ReentrantReadWriteLock lock;
    java::ReentrantReadWriteLock::WriteLock &writer = lock.writeLock();
    bool isHeldByOther = true;
    int holdsOfOther = -1;

    // Action, Assert
    EXPECT_FALSE(writer.isHeldByCurrentThread());
    EXPECT_EQ(0, writer.getHoldCount());
    writer.lock();
    writer.lock();
    java::Runnable task = [&]() {
        isHeldByOther = writer.isHeldByCurrentThread();
        holdsOfOther = writer.getHoldCount();
    };
    java::Thread thread(&task);
    thread.start();
    thread.join();
    EXPECT_FALSE(isHeldByOther);
    EXPECT_EQ(0, holdsOfOther);
    EXPECT_TRUE(writer.isHeldByCurrentThread());
    EXPECT_EQ(2, writer.getHoldCount());
    writer.unlock();
    writer.unlock();
    EXPECT_FALSE(writer.isHeldByCurrentThread());
}

TEST(ReentrantReadWriteLockTest, given_aLockThatIsHeld_when_anotherThreadWantsIt_then_itWaits)
{
    // Arrange
    java::ReentrantReadWriteLock lock;
    java::AtomicInteger started;
    java::AtomicInteger entered;
    java::Runnable task = [&]() {
        started.set(1);
        lock.writeLock().lock();
        entered.set(1);
        lock.writeLock().unlock();
    };
    java::Thread thread(&task);

    // Action
    lock.readLock().lock();
    thread.start();
    while ( started.get() == 0 ) {
        java::Thread::sleep(1);
    }
    java::Thread::sleep(20);
    const int enteredBefore = entered.get();
    lock.readLock().unlock();
    thread.join();

    // Assert
    EXPECT_EQ(0, enteredBefore);
    EXPECT_EQ(1, entered.get());
    EXPECT_FALSE(lock.isWriteLocked());
}
