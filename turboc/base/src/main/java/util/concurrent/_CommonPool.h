#ifndef __JAVA_COMMON_POOL__
#define __JAVA_COMMON_POOL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/_ParallelRange.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "java/util/function/IntConsumer.h"

/**
The threads behind the parallel streams: what `ForkJoinPool.commonPool()` is in
Java, only with the loops over a range that `IntStream` needs.

There is one thread less than processors, as the thread that asks for a loop
works in it too. The threads start with the first loops that need them, and
are reused by all of them. As the daemon threads of Java, they do not keep
the program alive: the pool is never destroyed.

A loop only waits for the calls that other threads have already started, so
the loops can be nested and be asked for from several threads. The threads
take first the last loop: the inner ones, that others wait for.

Without POSIX threads (`VITRAL_WITH_POSIX_THREADS`), or when the system does not
give any, the loops run in the thread that asks for them.
*/
class _CommonPool : public Runnable {
  private:
    ReentrantLock lock;
    // There is a loop with work to take
    /// OWN: never deleted, as the pool is not.
    Condition *workAvailable;
    // Guarded by `lock`, as all the attributes below
    /// BORROW: loops of the callers of `forRange`, which take them out before they end.
    ArrayList<_ParallelRange *> openRanges;
    /// OWN: never deleted, as the pool is not.
    ArrayList<Thread *> threads;
    int idleThreads;
    int maximumThreads;

    _CommonPool();
    _CommonPool(const _CommonPool &other);
    _CommonPool &operator=(const _CommonPool &other);

    void startThreads(int wanted);

    /// BORROW: `rangeRef`: valid during the call; never deleted here.
    void close(const _ParallelRange *rangeRef);

  public:
    static _CommonPool &getInstance();

    /** Calls `action.accept(i)` for each i from `start` to `end` - 1, and waits for all the calls. */
    void forRange(long start, long end, IntConsumer &action);

    /** The body of the threads. */
    virtual void run();
};

#endif
