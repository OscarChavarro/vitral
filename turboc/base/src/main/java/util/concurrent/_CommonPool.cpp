#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/Runtime.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/_CommonPool.h"

// Blocks for each thread: as the parallel streams of Java, that divide until
// there are four times more parts than threads
static const int BLOCKS_PER_THREAD = 4;

_CommonPool::_CommonPool()
    : lock(), workAvailable(lock.newCondition()), openRanges(), threads(), idleThreads(0), maximumThreads(0)
{
#ifdef VITRAL_WITH_POSIX_THREADS
    maximumThreads = Runtime::getRuntime().availableProcessors() - 1;
#endif
}

_CommonPool &
_CommonPool::getInstance()
{
    /// OWN: never deleted: its threads use it until the end of the program.
    static _CommonPool *instance = new _CommonPool();
    return *instance;
}

/**
Starts threads until there are as many free ones as wanted, or as many as there
can be. The caller has the lock.
*/
void
_CommonPool::startThreads(int wanted)
{
    for ( int i = idleThreads; i < wanted && threads.size() < maximumThreads; i++ ) {
        /// OWN: kept in `threads`; deleted here only when it does not start.
        Thread *thread = new Thread(this);
        BOOLEAN started = TRUE;
        try {
            thread->start();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const OutOfMemoryError & ) {
            started = FALSE;
        }
#endif
        if ( !started ) {
            // The loops go on with the threads that there are
            delete thread;
            maximumThreads = (int)(threads.size());
            return;
        }
        threads.add(thread);
    }
}

/**
Takes a loop out of the ones that the threads can choose. The caller has the
lock.
*/
void
_CommonPool::close(const _ParallelRange *rangeRef)
{
    for ( long int i = openRanges.size() - 1; i >= 0; i-- ) {
        if ( openRanges.get(i) == rangeRef ) {
            openRanges.remove(i);
            return;
        }
    }
}

void
_CommonPool::forRange(long start, long end, IntConsumer &action)
{
    const long size = end - start;
    lock.lock();
    const int available = maximumThreads;
    lock.unlock();
    if ( size <= 1 || available < 1 ) {
        for ( long n = start; n < end; n++ ) {
            action.accept(n);
        }
        return;
    }

    const long parts = ((long)available + 1) * BLOCKS_PER_THREAD;
    const long blockSize = size > parts ? size / parts : 1;
    const long blocks = (size + blockSize - 1) / blockSize;
    const int helpers = blocks - 1 < available ? (int)(blocks - 1) : available;
    _ParallelRange range(start, end, blockSize, action, lock);

    lock.lock();
    openRanges.add(&range);
    startThreads(helpers);
    if ( helpers >= idleThreads ) {
        workAvailable->signalAll();
    }
    else {
        for ( int i = 0; i < helpers; i++ ) {
            workAvailable->signal();
        }
    }
    lock.unlock();

    range.work();

    lock.lock();
    close(&range);
    range.awaitHelpers();
    lock.unlock();
    range.throwFailure();
}

void
_CommonPool::run()
{
    lock.lock();
    while ( TRUE ) {
        while ( openRanges.isEmpty() ) {
            idleThreads++;
            workAvailable->await();
            idleThreads--;
        }
        /// BORROW: loop of a caller of `forRange`, that waits for its helpers.
        _ParallelRange *rangeRef = openRanges.get(openRanges.size() - 1);
        if ( !rangeRef->isExhausted() ) {
            rangeRef->addHelper();
            lock.unlock();
            rangeRef->work();
            lock.lock();
            rangeRef->removeHelper();
        }
        // Without work to take: the threads have to see the other loops
        close(rangeRef);
    }
}
