#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalMonitorStateException.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/locks/ReentrantReadWriteLock.h"

/**
Asks for the two locks from its thread, and releases the ones that it gets.
*/
class LockProbe : public Runnable {
  private:
    /// BORROW: lock of the test; never deleted here.
    ReentrantReadWriteLock *lockRef;

  public:
    BOOLEAN canRead;
    BOOLEAN canWrite;
    BOOLEAN isWriter;
    BOOLEAN throwsRead;
    BOOLEAN throwsWrite;

    /// BORROW: `inLockRef`: lock of the test; never deleted here.
    LockProbe(ReentrantReadWriteLock *inLockRef):
        lockRef(inLockRef), canRead(FALSE), canWrite(FALSE), isWriter(FALSE),
        throwsRead(FALSE), throwsWrite(FALSE) {}

    virtual void run()
    {
        isWriter = lockRef->isWriteLockedByCurrentThread();
#ifndef VSDK_WITHOUT_EXCEPTIONS
        try {
            lockRef->readLock().unlock();
        }
        catch ( const IllegalMonitorStateException & ) {
            throwsRead = TRUE;
        }
        try {
            lockRef->writeLock().unlock();
        }
        catch ( const IllegalMonitorStateException & ) {
            throwsWrite = TRUE;
        }
#endif
        canRead = lockRef->readLock().tryLock();
        if ( canRead ) {
            lockRef->readLock().unlock();
        }
        canWrite = lockRef->writeLock().tryLock();
        if ( canWrite ) {
            lockRef->writeLock().unlock();
        }
    }

    void runInOtherThread()
    {
        Thread thread(this);
        thread.start();
        thread.join();
    }
};

/** Two numbers that change together. */
class LockedPairWriter : public Runnable {
  private:
    /// BORROW: lock of the test; never deleted here.
    ReentrantReadWriteLock *lockRef;

  public:
    long first;
    long second;

    /// BORROW: `inLockRef`: lock of the test; never deleted here.
    LockedPairWriter(ReentrantReadWriteLock *inLockRef):
        lockRef(inLockRef), first(0), second(0) {}
    virtual void run()
    {
        for ( int i = 0; i < 5000; i++ ) {
            lockRef->writeLock().lock();
            first++;
            second++;
            lockRef->writeLock().unlock();
        }
    }
};

/** Looks at the two numbers. */
class LockedPairReader : public Runnable {
  private:
    /// BORROW: lock of the test; never deleted here.
    ReentrantReadWriteLock *lockRef;
    /// BORROW: numbers of the test; never deleted here.
    const LockedPairWriter *pairRef;

  public:
    BOOLEAN isWrong;

    /// BORROW: `inLockRef`, `inPairRef`: objects of the test; never deleted here.
    LockedPairReader(ReentrantReadWriteLock *inLockRef, const LockedPairWriter *inPairRef):
        lockRef(inLockRef), pairRef(inPairRef), isWrong(FALSE) {}
    virtual void run()
    {
        for ( int i = 0; i < 5000; i++ ) {
            lockRef->readLock().lock();
            if ( pairRef->first != pairRef->second ) {
                isWrong = TRUE;
            }
            lockRef->readLock().unlock();
        }
    }
};

TEST(ReentrantReadWriteLockTest, CountsItsHolds)
{
    ReentrantReadWriteLock lock;
    lock.readLock().lock();
    lock.readLock().lock();
    EXPECT_EQ(2, lock.getReadLockCount());
    EXPECT_EQ(2, lock.getReadHoldCount());
    EXPECT_FALSE(lock.writeLock().tryLock());
    lock.readLock().unlock();
    lock.readLock().unlock();
    EXPECT_EQ(0, lock.getReadLockCount());
    lock.writeLock().lock();
    lock.writeLock().lock();
    EXPECT_EQ(2, lock.getWriteHoldCount());
    EXPECT_TRUE(lock.isWriteLockedByCurrentThread());
    lock.writeLock().unlock();
    EXPECT_TRUE(lock.isWriteLocked());
    lock.writeLock().unlock();
    EXPECT_FALSE(lock.isWriteLocked());
}

TEST(ReentrantReadWriteLockTest, ThrowsWhenTheLockIsNotHeld)
{
    ReentrantReadWriteLock lock;
    EXPECT_THROW(lock.readLock().unlock(), IllegalMonitorStateException);
    EXPECT_THROW(lock.writeLock().unlock(), IllegalMonitorStateException);
}

#ifndef VITRAL_WITHOUT_PTHREADS
TEST(ReentrantReadWriteLockTest, SharesTheReadLockAndNotTheWriteOne)
{
    ReentrantReadWriteLock lock;
    LockProbe probe(&lock);

    lock.readLock().lock();
    probe.runInOtherThread();
    EXPECT_TRUE(probe.canRead);
    EXPECT_FALSE(probe.canWrite);
    EXPECT_TRUE(probe.throwsRead);
    lock.readLock().unlock();

    lock.writeLock().lock();
    probe.runInOtherThread();
    EXPECT_FALSE(probe.canRead);
    EXPECT_FALSE(probe.canWrite);
    EXPECT_FALSE(probe.isWriter);
    EXPECT_TRUE(probe.throwsWrite);

    // The writer becomes a reader
    lock.readLock().lock();
    lock.writeLock().unlock();
    probe.runInOtherThread();
    EXPECT_TRUE(probe.canRead);
    EXPECT_FALSE(probe.canWrite);
    lock.readLock().unlock();
    probe.runInOtherThread();
    EXPECT_TRUE(probe.canWrite);
}

TEST(ReentrantReadWriteLockTest, KeepsTheDataWholeWithSeveralThreads)
{
    ReentrantReadWriteLock lock;
    LockedPairWriter pair(&lock);
    LockedPairReader reader(&lock, &pair);
    Thread firstWriter(&pair);
    Thread secondWriter(&pair);
    Thread firstReader(&reader);
    Thread secondReader(&reader);
    firstWriter.start();
    firstReader.start();
    secondWriter.start();
    secondReader.start();
    firstWriter.join();
    firstReader.join();
    secondWriter.join();
    secondReader.join();
    EXPECT_FALSE(reader.isWrong);
    EXPECT_EQ(10000L, pair.first);
}
#endif

VITRAL_TEST_MAIN()
