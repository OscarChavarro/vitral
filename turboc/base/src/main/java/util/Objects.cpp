#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/Objects.h"

// Unsigned integer of 32 bits
#ifdef __TURBOC__
typedef unsigned long ObjectsWord;
#else
typedef unsigned int ObjectsWord;
#endif

/// BORROW: `bytesRef`: valid during the call; never deleted here.
long
vsdkHashBytes(const void *bytesRef, size_t length)
{
    /// BORROW: parameter `bytesRef`; valid in this function; never deleted here.
    const unsigned char *currentRef = (const unsigned char *)bytesRef;
    unsigned long hash = 0;
    for ( size_t i = 0; i < length; i++ ) {
        hash = (31UL * hash + currentRef[i]) & 0xFFFFFFFFUL;
    }
    return vsdkJavaInt(hash);
}

/**
As Java `Float.hashCode`: the bits of the number.
*/
long
vsdkHashCode(const float &value)
{
    if ( value != value ) {
        return 0x7FC00000L;
    }
    ObjectsWord bits;
    memcpy(&bits, &value, sizeof(bits));
    return vsdkJavaInt(bits);
}

/**
As Java `Double.hashCode`: the two halves of the bits of the number, xored.
*/
long
vsdkHashCode(const double &value)
{
    if ( value != value ) {
        return 0x7FF80000L;
    }
    ObjectsWord halves[2];
    memcpy(halves, &value, sizeof(halves));
    return vsdkJavaInt(halves[0] ^ halves[1]);
}

int
vsdkCompareKeys(const float &a, const float &b)
{
    return Double::compare(a, b);
}

int
vsdkCompareKeys(const double &a, const double &b)
{
    return Double::compare(a, b);
}

// Out of the header, so that `checkIndex` stays small enough to be inlined
void
vsdkThrowIndexOutOfBounds(long index, long length)
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String message("Index ");
    message += String::valueOf(index);
    message += " out of bounds for length ";
    message += String::valueOf(length);
    throw IndexOutOfBoundsException(message);
}
