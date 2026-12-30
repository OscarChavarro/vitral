#ifndef __JAVA_REENTRANT_READ_WRITE_LOCK__
#define __JAVA_REENTRANT_READ_WRITE_LOCK__

#include <pthread.h>

namespace java {

/**
Emulation of `java.util.concurrent.locks.ReentrantReadWriteLock`, in its default
(not fair) mode: many threads can have the read lock at the same time, or one
the write lock. A thread that has the write lock can take the read one, and then
release the first: it is left with the second. The contrary, as in Java, waits
forever. As in the JDK, the state is one integer (readers in the upper half,
holds of the writer in the lower one), so that a lock that nobody disputes costs
one atomic operation.
*/
class ReentrantReadWriteLock {
  public:
    /** Lock returned by `readLock()`. */
    class ReadLock {
      private:
        /// BORROW: lock that has this object as a member, and lives as long as it; never deleted
        /// here.
        ReentrantReadWriteLock &owner;

      public:
        /** Protected in Java: only the lock makes it. */
        explicit ReadLock(ReentrantReadWriteLock &owner) : owner(owner) {}

        void lock();
        bool tryLock();

        /** @throws IllegalMonitorStateException when the calling thread does not have the read lock */
        void unlock();
    };

    /** Lock returned by `writeLock()`. */
    class WriteLock {
      private:
        /// BORROW: lock that has this object as a member, and lives as long as it; never deleted
        /// here.
        ReentrantReadWriteLock &owner;

      public:
        /** Protected in Java: only the lock makes it. */
        explicit WriteLock(ReentrantReadWriteLock &owner) : owner(owner) {}

        void lock();
        bool tryLock();

        /** @throws IllegalMonitorStateException when the calling thread does not have the write lock */
        void unlock();
        bool isHeldByCurrentThread() const;
        int getHoldCount() const;
    };

  private:
    static const unsigned int SHARED_UNIT = 0x10000U;
    static const unsigned int EXCLUSIVE_MASK = 0xFFFFU;

    unsigned int state;
    int waitingThreads;
    pthread_t writer; // valid while the state has holds of the writer
    pthread_mutex_t mutex;
    pthread_cond_t released;
    ReadLock readerLock;
    WriteLock writerLock;

    bool tryShared();
    bool tryExclusive();
    void acquire(bool (ReentrantReadWriteLock::*attempt)());
    void wakeUpWaitingThreads();

  public:
    ReentrantReadWriteLock();
    ~ReentrantReadWriteLock();
    ReentrantReadWriteLock(const ReentrantReadWriteLock &) = delete;
    ReentrantReadWriteLock &operator=(const ReentrantReadWriteLock &) = delete;

    ReadLock &readLock() { return readerLock; }

    WriteLock &writeLock() { return writerLock; }

    int getReadLockCount() const;
    /** @return the number of times that the calling thread has the read lock */
    int getReadHoldCount() const;
    bool isWriteLocked() const;
    bool isWriteLockedByCurrentThread() const;
    int getWriteHoldCount() const;
};

}

#endif
