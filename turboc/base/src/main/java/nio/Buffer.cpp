#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/Buffer.h"

Buffer &
Buffer::position(int newPosition)
{
    if ( newPosition > limitIndex ) {
        throw IllegalArgumentException(String("newPosition > limit: (") + String::valueOf(newPosition) +
            " > " + String::valueOf(limitIndex) + ")");
    }
    if ( newPosition < 0 ) {
        throw IllegalArgumentException(String("newPosition < 0: (") + String::valueOf(newPosition) + " < 0)");
    }
    positionIndex = newPosition;
    return *this;
}

Buffer &
Buffer::limit(int newLimit)
{
    if ( newLimit > capacityCount ) {
        throw IllegalArgumentException(String("newLimit > capacity: (") + String::valueOf(newLimit) +
            " > " + String::valueOf(capacityCount) + ")");
    }
    if ( newLimit < 0 ) {
        throw IllegalArgumentException(String("newLimit < 0: (") + String::valueOf(newLimit) + " < 0)");
    }
    limitIndex = newLimit;
    if ( positionIndex > newLimit ) {
        positionIndex = newLimit;
    }
    return *this;
}

Buffer &
Buffer::clear()
{
    positionIndex = 0;
    limitIndex = capacityCount;
    return *this;
}

Buffer &
Buffer::flip()
{
    limitIndex = positionIndex;
    positionIndex = 0;
    return *this;
}
