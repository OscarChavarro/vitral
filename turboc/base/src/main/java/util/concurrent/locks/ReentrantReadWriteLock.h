#ifndef __REENTRANT_READ_WRITE_LOCK__
#define __REENTRANT_READ_WRITE_LOCK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/_ReadWriteLockState.h"

/**
Lock returned by `ReentrantReadWriteLock.readLock()` (internal to it).

C++ port note: legacy compilers do not let a nested class use the private
members of the lock, so the two locks take its state.
*/
class _ReadLock {
  private:
    /// BORROW: state of the lock that made this one; must outlive it; never deleted here.
    _ReadWriteLockState *stateRef;

    _ReadLock(const _ReadLock &other);
    _ReadLock &operator=(const _ReadLock &other);

  public:
    /// BORROW: `inStateRef`: kept in attribute `stateRef` (see its owner); never deleted here.
    explicit _ReadLock(_ReadWriteLockState *inStateRef) : stateRef(inStateRef) {}

    void lock() { stateRef->lockRead(); }
    BOOLEAN tryLock() { return stateRef->tryLockRead(); }

    /**
    @throws IllegalMonitorStateException when the calling thread does not have
    the read lock
    */
    void unlock() { stateRef->unlockRead(); }
};

/**
Lock returned by `ReentrantReadWriteLock.writeLock()` (internal to it).
*/
class _WriteLock {
  private:
    /// BORROW: state of the lock that made this one; must outlive it; never deleted here.
    _ReadWriteLockState *stateRef;

    _WriteLock(const _WriteLock &other);
    _WriteLock &operator=(const _WriteLock &other);

  public:
    /// BORROW: `inStateRef`: kept in attribute `stateRef` (see its owner); never deleted here.
    explicit _WriteLock(_ReadWriteLockState *inStateRef) : stateRef(inStateRef) {}

    void lock() { stateRef->lockWrite(); }
    BOOLEAN tryLock() { return stateRef->tryLockWrite(); }

    /**
    @throws IllegalMonitorStateException when the calling thread does not have
    the write lock
    */
    void unlock() { stateRef->unlockWrite(); }
    BOOLEAN isHeldByCurrentThread() const { return stateRef->getWriteHoldCount() > 0; }
    long getHoldCount() const { return stateRef->getWriteHoldCount(); }
};

/**
Emulation of `java.util.concurrent.locks.ReentrantReadWriteLock`, in its
default (not fair) mode: many threads can have the read lock at the same time,
or one the write lock. A thread that has the write lock can take the read one,
and then release the first: it is left with the second. The contrary, as in
Java, waits forever.
*/
class ReentrantReadWriteLock {
  private:
    _ReadWriteLockState state;
    _ReadLock readerLock;
    _WriteLock writerLock;

    ReentrantReadWriteLock(const ReentrantReadWriteLock &other);
    ReentrantReadWriteLock &operator=(const ReentrantReadWriteLock &other);

  public:
    ReentrantReadWriteLock() : state(), readerLock(&state), writerLock(&state) {}

    _ReadLock &readLock() { return readerLock; }
    _WriteLock &writeLock() { return writerLock; }

    long getReadLockCount() { return state.getReadLockCount(); }
    /**
    @return the number of times that the calling thread has the read lock
    */
    long getReadHoldCount() { return state.getReadHoldCount(); }
    BOOLEAN isWriteLocked() { return state.isWriteLocked(); }
    BOOLEAN isWriteLockedByCurrentThread() { return state.getWriteHoldCount() > 0; }
    long getWriteHoldCount() { return state.getWriteHoldCount(); }
};

#endif
