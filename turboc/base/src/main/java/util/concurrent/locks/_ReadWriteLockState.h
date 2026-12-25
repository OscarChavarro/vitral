#ifndef __READ_WRITE_LOCK_STATE__
#define __READ_WRITE_LOCK_STATE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"
#include "java/util/concurrent/locks/_ReadHolds.h"

/**
Who has a `ReentrantReadWriteLock` (internal to it), as its `Sync` in the JDK.

C++ port note: C++98 has no atomic operations, so all the state is protected
by a mutex.
*/
class _ReadWriteLockState {
  private:
    pthread_mutex_t mutex;
    pthread_cond_t released;
    pthread_t writer; // valid while `writeHolds` is not zero
    long writeHolds;
    long readLocks;
    /// OWN: list with one element per thread that read; deleted in the destructor.
    _ReadHolds *firstHolds;

    _ReadWriteLockState(const _ReadWriteLockState &other);
    _ReadWriteLockState &operator=(const _ReadWriteLockState &other);

    // Called with the mutex taken
    BOOLEAN isWriter() const;
    /// BORROW (return): element of the calling thread with some lock, or null.
    _ReadHolds *findHolds() const;
    BOOLEAN takeRead();
    BOOLEAN takeWrite();

  public:
    _ReadWriteLockState();
    ~_ReadWriteLockState();

    void lockRead();
    BOOLEAN tryLockRead();
    void unlockRead();
    void lockWrite();
    BOOLEAN tryLockWrite();
    void unlockWrite();

    long getReadLockCount();
    long getReadHoldCount();
    BOOLEAN isWriteLocked();
    long getWriteHoldCount();
};

#endif
