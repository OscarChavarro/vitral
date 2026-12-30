#ifndef __WRITE_LOCK_GUARD__
#define __WRITE_LOCK_GUARD__

#include "java/util/concurrent/locks/ReentrantReadWriteLock.h"

/**
Holds the write lock of a `java::ReentrantReadWriteLock` during its lifetime, as
`ReentrantLockGuard` does with a `java::ReentrantLock`.
*/
class WriteLockGuard {
  private:
    /// BORROW: lock of the caller; must outlive this guard; never deleted here.
    java::ReentrantReadWriteLock::WriteLock &lock;

  public:
    explicit WriteLockGuard(java::ReentrantReadWriteLock &inLock) : lock(inLock.writeLock())
    {
        lock.lock();
    }

    WriteLockGuard(const WriteLockGuard &) = delete;
    WriteLockGuard &operator=(const WriteLockGuard &) = delete;

    ~WriteLockGuard()
    {
        lock.unlock();
    }
};

#endif
