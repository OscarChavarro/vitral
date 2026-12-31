#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/RuntimeException.h"
#include "java/lang/Throwable.h"
#include "java/util/concurrent/_ParallelRange.h"

_ParallelRange::_ParallelRange(long start, long inEnd, long inBlockSize, IntConsumer &inAction,
    ReentrantLock &inPoolLock)
    : end(inEnd), blockSize(inBlockSize), actionRef(inAction), poolLockRef(inPoolLock),
      finished(inPoolLock.newCondition()), next(start), helpers(0), failed(FALSE), failure()
{
}

_ParallelRange::~_ParallelRange()
{
    delete finished;
}

BOOLEAN
_ParallelRange::isExhausted() const
{
    return next >= end;
}

/**
Keeps the first failure, and leaves no blocks to take
*/
void
_ParallelRange::fail(const String &message)
{
    poolLockRef.lock();
    next = end;
    if ( !failed ) {
        failed = TRUE;
        failure = message;
    }
    poolLockRef.unlock();
}

void
_ParallelRange::work()
{
    try {
        while ( TRUE ) {
            poolLockRef.lock();
            const long first = next;
            const long last = end - first > blockSize ? first + blockSize : end;
            next = last;
            poolLockRef.unlock();
            if ( first >= end ) {
                return;
            }
            for ( long i = first; i < last; i++ ) {
                actionRef.accept(i);
            }
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const Throwable &e ) {
        fail(e.getMessage());
    }
    catch ( ... ) {
        fail("unknown exception");
    }
#endif
}

void
_ParallelRange::addHelper()
{
    helpers++;
}

void
_ParallelRange::removeHelper()
{
    helpers--;
    if ( helpers == 0 ) {
        finished->signal();
    }
}

void
_ParallelRange::awaitHelpers()
{
    while ( helpers > 0 ) {
        finished->await();
    }
}

void
_ParallelRange::throwFailure() const
{
    if ( failed ) {
        throw RuntimeException(failure);
    }
}
