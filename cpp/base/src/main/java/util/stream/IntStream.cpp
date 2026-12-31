#include "java/lang/IllegalStateException.h"
#include "java/util/concurrent/_CommonPool.h"
#include "java/util/stream/IntStream.h"

namespace java {

IntStream::IntStream(int inStart, int inEnd) : start(inStart), end(inEnd), parallelMode(false), linked(false)
{
}

IntStream
IntStream::range(int startInclusive, int endExclusive)
{
    return IntStream(startInclusive, endExclusive);
}

IntStream &
IntStream::parallel()
{
    parallelMode = true;
    return *this;
}

IntStream &
IntStream::sequential()
{
    parallelMode = false;
    return *this;
}

bool
IntStream::isParallel() const
{
    return parallelMode;
}

void
IntStream::forEach(const IntConsumer &action)
{
    if ( linked ) {
        throw IllegalStateException("stream has already been operated upon or closed");
    }
    linked = true;
    if ( parallelMode ) {
        _CommonPool::getInstance().forRange(start, end, action);
        return;
    }
    for ( int i = start; i < end; i++ ) {
        action.accept(i);
    }
}

}
