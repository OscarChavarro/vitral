#ifndef __JAVA_PARALLEL_RANGE__
#define __JAVA_PARALLEL_RANGE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "java/util/function/IntConsumer.h"

/**
A parallel loop over the numbers of a range, shared by the threads that work in
it (see `_CommonPool`): each one takes the next block of consecutive numbers
until there are none.
*/
class _ParallelRange {
  private:
    const long end;
    const long blockSize;
    /// BORROW: action of the caller of the loop, that waits for its end.
    IntConsumer &actionRef;
    /// BORROW: lock of the pool; guards the attributes below.
    ReentrantLock &poolLockRef;
    /// OWN: deleted in the destructor.
    Condition *finished;
    long next;
    int helpers;
    BOOLEAN failed;
    String failure;

    _ParallelRange(const _ParallelRange &other);
    _ParallelRange &operator=(const _ParallelRange &other);

    void fail(const String &message);

  public:
    /// BORROW: `inAction`, `inPoolLock`: kept in attributes; must outlive this object.
    _ParallelRange(long start, long inEnd, long inBlockSize, IntConsumer &inAction,
        ReentrantLock &inPoolLock);
    ~_ParallelRange();

    /** @return true when there are no more blocks to take. The caller has the lock of the pool. */
    BOOLEAN isExhausted() const;

    /** Takes blocks and runs them, until there are none. It does not throw. */
    void work();

    /** A thread of the pool begins to work here. The caller has the lock of the pool. */
    void addHelper();

    /** A thread of the pool stops working here. The caller has the lock of the pool. */
    void removeHelper();

    /** Waits until no thread of the pool works here. The caller has the lock of the pool. */
    void awaitHelpers();

    /** Throws the failure of an action, if there is any. The loop has to be finished. */
    void throwFailure() const;
};

#endif
