#include "java/util/Objects.h"

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"

namespace java {

// Out of the header, so that `checkIndex` stays small enough to be inlined
void
Objects::throwIndexOutOfBounds(long int index, long int length)
{
    throw IndexOutOfBoundsException(
        String("Index ") + String::valueOf(index) + " out of bounds for length " + String::valueOf(length));
}

}
