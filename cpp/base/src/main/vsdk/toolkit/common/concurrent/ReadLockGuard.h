#ifndef __READ_LOCK_GUARD__
#define __READ_LOCK_GUARD__

#include "java/util/concurrent/locks/ReentrantReadWriteLock.h"

/**
Holds the read lock of a `java::ReentrantReadWriteLock` during its lifetime, as
`ReentrantLockGuard` does with a `java::ReentrantLock`.
*/
class ReadLockGuard {
  private:
    /// BORROW: lock of the caller; must outlive this guard; never deleted here.
    java::ReentrantReadWriteLock::ReadLock &lock;

  public:
    explicit ReadLockGuard(java::ReentrantReadWriteLock &inLock) : lock(inLock.readLock())
    {
        lock.lock();
    }

    ReadLockGuard(const ReadLockGuard &) = delete;
    ReadLockGuard &operator=(const ReadLockGuard &) = delete;

    ~ReadLockGuard()
    {
        lock.unlock();
    }
};

#endif
