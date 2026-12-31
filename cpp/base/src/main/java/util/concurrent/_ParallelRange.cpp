#include "java/util/concurrent/_ParallelRange.h"

namespace java {

_ParallelRange::_ParallelRange(long long start, long long inEnd, long long inBlockSize, const IntConsumer &inAction,
    ReentrantLock &inPoolLock)
    : end(inEnd), blockSize(inBlockSize), actionRef(inAction), next(start), poolLockRef(inPoolLock),
      finished(inPoolLock.newCondition()), helpers(0), failure()
{
}

_ParallelRange::~_ParallelRange()
{
    delete finished;
}

bool
_ParallelRange::isExhausted() const
{
    return next.get() >= end;
}

void
_ParallelRange::work()
{
    try {
        for ( long long first = next.getAndAdd(blockSize); first < end; first = next.getAndAdd(blockSize) ) {
            const long long last = first + blockSize < end ? first + blockSize : end;
            for ( long long i = first; i < last; i++ ) {
                actionRef.accept(static_cast<int>(i));
            }
        }
    }
    catch ( ... ) {
        next.set(end);
        poolLockRef.lock();
        if ( !failure ) {
            failure = std::current_exception();
        }
        poolLockRef.unlock();
    }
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
_ParallelRange::rethrowFailure() const
{
    if ( failure ) {
        std::rethrow_exception(failure);
    }
}

}
