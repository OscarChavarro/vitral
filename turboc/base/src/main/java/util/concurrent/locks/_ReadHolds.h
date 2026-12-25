#ifndef __READ_HOLDS__
#define __READ_HOLDS__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

/**
The times that a thread has the read lock (internal to
`ReentrantReadWriteLock`), as `HoldCounter` of the JDK, in a list with the
ones of the other threads.
*/
class _ReadHolds {
  private:
    pthread_t thread;
    long count;
    /// OWN: next one of the list, or null; deleted by `_ReadWriteLockState`.
    _ReadHolds *next;

    _ReadHolds(const _ReadHolds &other);
    _ReadHolds &operator=(const _ReadHolds &other);

  public:
    /// OWN: `inNext`: ownership passes to this object.
    _ReadHolds(pthread_t inThread, _ReadHolds *inNext) :
        thread(inThread), count(0), next(inNext) {}

    BOOLEAN isOf(pthread_t other) const { return pthread_equal(thread, other) != 0; }
    void setThread(pthread_t inThread) { thread = inThread; }
    long getCount() const { return count; }
    void setCount(long inCount) { count = inCount; }
    /// BORROW (return): next one of the list, or null; never deleted by the caller.
    _ReadHolds *getNext() const { return next; }
};

#endif
