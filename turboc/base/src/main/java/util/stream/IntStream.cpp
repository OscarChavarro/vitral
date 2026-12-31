#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/concurrent/_CommonPool.h"
#include "java/util/stream/IntStream.h"

IntStream::IntStream(long inStart, long inEnd) : start(inStart), end(inEnd), parallelMode(FALSE), linked(FALSE)
{
}

IntStream
IntStream::range(long startInclusive, long endExclusive)
{
    return IntStream(startInclusive, endExclusive);
}

IntStream &
IntStream::parallel()
{
    parallelMode = TRUE;
    return *this;
}

IntStream &
IntStream::sequential()
{
    parallelMode = FALSE;
    return *this;
}

BOOLEAN
IntStream::isParallel() const
{
    return parallelMode;
}

void
IntStream::forEach(IntConsumer &action)
{
    if ( linked ) {
        throw IllegalStateException("stream has already been operated upon or closed");
    }
    linked = TRUE;
    if ( parallelMode ) {
        _CommonPool::getInstance().forRange(start, end, action);
        return;
    }
    for ( long i = start; i < end; i++ ) {
        action.accept(i);
    }
}
