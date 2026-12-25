#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/Arrays.h"

// Almost all the numbers are different, so they are compared first

BOOLEAN
vsdkGoesBefore(const double &a, const double &b)
{
    if ( a < b ) {
        return TRUE;
    }
    if ( a > b ) {
        return FALSE;
    }
    return Double::compare(a, b) < 0;
}

BOOLEAN
vsdkGoesBefore(const float &a, const float &b)
{
    const double first = a;
    const double second = b;
    return vsdkGoesBefore(first, second);
}

void
vsdkCheckArrayRange(long fromIndex, long toIndex)
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    if ( fromIndex > toIndex ) {
        String message("fromIndex(");
        message += String::valueOf(fromIndex);
        message += ") > toIndex(";
        message += String::valueOf(toIndex);
        message += ")";
        throw IllegalArgumentException(message);
    }
    if ( fromIndex < 0 ) {
        String message("Array index out of range: ");
        message += String::valueOf(fromIndex);
        throw ArrayIndexOutOfBoundsException(message);
    }
}
