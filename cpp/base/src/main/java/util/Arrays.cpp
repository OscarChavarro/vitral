#include "java/util/Arrays.h"

#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"

namespace java {

// Numbers that are equal for C++, or NaN
bool
_ArraysOrder<double>::isBefore(double a, double b)
{
    return Double::compare(a, b) < 0;
}

// Out of the header, so that `checkRange` stays small enough to be inlined
void
Arrays::throwWrongRange(long fromIndex, long toIndex)
{
    if ( fromIndex > toIndex ) {
        throw IllegalArgumentException(String("fromIndex(") + String::valueOf(fromIndex) +
            ") > toIndex(" + String::valueOf(toIndex) + ")");
    }
    throw ArrayIndexOutOfBoundsException(
        String("Array index out of range: ") + String::valueOf(fromIndex));
}

}
