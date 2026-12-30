#ifndef __REENTRANT_LOCK_GUARD__
#define __REENTRANT_LOCK_GUARD__

#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Holds a `java::ReentrantLock` during its lifetime, as the `synchronized`
blocks (or the `lock(); try { ... } finally { unlock(); }` idiom) of Java:
the lock is also released when an exception leaves the block.
*/
class ReentrantLockGuard {
  private:
    /// BORROW: lock of the caller; must outlive this guard; never deleted here.
    java::ReentrantLock &lock;
    bool isLocked;

  public:
    explicit ReentrantLockGuard(java::ReentrantLock &inLock) : lock(inLock), isLocked(true)
    {
        lock.lock();
    }

    /** With `isNeeded` false the lock is not taken: for objects that only
    sometimes are shared between threads. */
    ReentrantLockGuard(java::ReentrantLock &inLock, bool isNeeded) : lock(inLock), isLocked(isNeeded)
    {
        if ( isLocked ) {
            lock.lock();
        }
    }

    ReentrantLockGuard(const ReentrantLockGuard &) = delete;
    ReentrantLockGuard &operator=(const ReentrantLockGuard &) = delete;

    ~ReentrantLockGuard()
    {
        if ( isLocked ) {
            lock.unlock();
        }
    }
};

#endif
