#ifndef __OBJECTS__
#define __OBJECTS__

#include <stddef.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
Equality of two values (internal to `Objects`). Turbo C++ 3.0 compiles every
member of the class templates it uses, also for element types without
operator==, so there the generic version compares the bytes (as == does for
numbers and pointers; its arguments go by value, as it does not deduce
`const T &` from pointers), and the classes with `equals` or operator==
declare an exact overload (taken before the template) that calls it.
VSDK_CHECK_ELEMENT_EQUALITY leaves the generic version undefined, so linking
with a modern compiler names the element types compared with it.
*/
#if defined(__TURBOC__)
template <class T> BOOLEAN
vsdkEquals(T a, T b)
{
    return memcmp(&a, &b, sizeof(T)) == 0;
}
#elif defined(VSDK_CHECK_ELEMENT_EQUALITY)
template <class T> BOOLEAN
vsdkEquals(const T &a, const T &b);
#else
template <class T> BOOLEAN
vsdkEquals(const T &a, const T &b)
{
    return a == b;
}
#endif

/**
As Java `Double.equals`, for elements and keys that Java boxes: NaN is equal
to NaN, and 0.0 is not equal to -0.0.
*/
inline BOOLEAN
vsdkEquals(const double &a, const double &b)
{
    if ( a == b ) {
        return a != 0.0 || memcmp(&a, &b, sizeof(double)) == 0;
    }
    return a != a && b != b;
}

/**
As Java `Float.equals`, see the one of `double`.
*/
inline BOOLEAN
vsdkEquals(const float &a, const float &b)
{
    if ( a == b ) {
        return a != 0.0F || memcmp(&a, &b, sizeof(float)) == 0;
    }
    return a != a && b != b;
}

/**
The `int` of Java with these 32 bits (the higher ones are not used), in a
`long`, as `int` has 16 bits in Turbo C++ 3.0.
*/
inline long
vsdkJavaInt(unsigned long bits)
{
#ifdef __TURBOC__
    return (long)bits;
#else
    return (int)((unsigned int)bits);
#endif
}

/// BORROW: `bytesRef`: valid during the call; never deleted here.
long vsdkHashBytes(const void *bytesRef, size_t length);

/**
Hash of a value (internal to `Objects`): the `hashCode` of Java, an exact
number of 32 bits in every platform. The overloads below are the ones of the
classes that box the primitive types in Java. A class used as a key declares
its own `vsdkEquals` and `vsdkHashCode` (as in Java `equals` and `hashCode`),
and `vsdkCompareKeys` when it is `Comparable`.

C++ port note: the generic version is left undefined, so that a key without
hash does not link. The legacy compilers take the bytes of the value: Turbo
C++ 3.0 compiles `Objects::hashCode` also for the elements of the lists, which
have no hash (by value, as in `vsdkEquals`), and gcc 2.7 does not choose the
version of the pointers before the generic one.
*/
#if defined(__TURBOC__)
template <class T> long
vsdkHashCode(T value)
{
    return vsdkHashBytes(&value, sizeof(T));
}
#elif defined(__GNUC__) && __GNUC__ < 3
template <class T> long
vsdkHashCode(const T &value)
{
    return vsdkHashBytes(&value, sizeof(T));
}
#else
template <class T> long
vsdkHashCode(const T &value);
#endif

inline long vsdkHashCode(const char &value) { return value; }
inline long vsdkHashCode(const unsigned char &value) { return value; }
inline long vsdkHashCode(const short &value) { return value; }
inline long vsdkHashCode(const unsigned short &value) { return value; }
inline long vsdkHashCode(const int &value) { return value; }
inline long vsdkHashCode(const unsigned int &value) { return vsdkJavaInt(value); }

inline long
vsdkHashCode(const unsigned long &value)
{
    // Shifted twice: 32 places are too many for a `long` of 32 bits
    return vsdkJavaInt(value ^ ((value >> 16) >> 16));
}

inline long
vsdkHashCode(const long &value)
{
    const unsigned long bits = (unsigned long)value;
    if ( sizeof(long) == 4 && value < 0 ) {
        // The high half of the `long` of Java repeats the sign
        return vsdkJavaInt(~bits);
    }
    return vsdkHashCode(bits);
}

#ifdef VSDK_HAS_LONG_LONG
inline long
vsdkHashCode(const unsigned long long &value)
{
    return vsdkJavaInt((unsigned long)((value ^ (value >> 32)) & VSDK_ULL(0xFFFFFFFF)));
}

inline long
vsdkHashCode(const long long &value)
{
    const unsigned long long bits = (unsigned long long)value;
    return vsdkHashCode(bits);
}
#endif

long vsdkHashCode(const float &value);
long vsdkHashCode(const double &value);

#if !defined(__TURBOC__) && !(defined(__GNUC__) && __GNUC__ < 3)
/**
A pointer is a Java reference without `hashCode`: an identity hash, from its
address. The lowest bits, equal in all the addresses, are dropped.
*/
/// BORROW: `valueRef`: only its address is used; never deleted here.
template <class T> inline long
vsdkHashCode(T *valueRef)
{
    const unsigned long bits = ((unsigned long)valueRef) >> 4;
    return vsdkHashCode(bits);
}
#endif

/**
Order of two keys with the same hash (internal to `HashMap`): the one of
`compareTo` for the classes that declare an overload, the one of the numbers,
and none (0) for the other types.
*/
#if defined(__TURBOC__)
template <class T> int
vsdkCompareKeys(T, T)
{
    return 0;
}
#else
template <class T> inline int
vsdkCompareKeys(const T &, const T &)
{
    return 0;
}
#endif

inline int
vsdkCompareKeys(const int &a, const int &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

inline int
vsdkCompareKeys(const unsigned int &a, const unsigned int &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

inline int
vsdkCompareKeys(const long &a, const long &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

inline int
vsdkCompareKeys(const unsigned long &a, const unsigned long &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

#ifdef VSDK_HAS_LONG_LONG
inline int
vsdkCompareKeys(const long long &a, const long long &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

inline int
vsdkCompareKeys(const unsigned long long &a, const unsigned long long &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}
#endif

int vsdkCompareKeys(const float &a, const float &b);
int vsdkCompareKeys(const double &a, const double &b);

/**
@throws IndexOutOfBoundsException always
*/
void vsdkThrowIndexOutOfBounds(long index, long length);

/**
Emulation of `java.util.Objects`.

C++ port note: legacy compilers (gcc 2.7, Turbo C++ 3.0) have no member
templates, so the class itself is a template on the type of the values.
*/
template <class T>
class Objects {
  public:
    /**
    As Java `Objects.equals`: `a.equals(b)` for the types that declare a
    `vsdkEquals` (the emulations of Java classes), and `==` for the
    primitive types and pointers (Java references compared by identity).
    */
    static BOOLEAN equals(const T &a, const T &b)
    {
        return vsdkEquals(a, b);
    }

    /**
    As Java `Objects.hashCode`: `a.hashCode()` for the types that declare a
    `vsdkHashCode`, the hash of the Java class that boxes the primitive types,
    and an identity hash for pointers.
    @return a number of 32 bits (`long`, as `int` has 16 bits in Turbo C++)
    */
    static long hashCode(const T &a)
    {
        return vsdkHashCode(a);
    }

    /**
    As Java `Objects.checkIndex`.
    @return `index`
    @throws IndexOutOfBoundsException when `index < 0` or `index >= length`
    */
    static long checkIndex(long index, long length)
    {
        // One comparison: a negative index is a very large unsigned one
        if ( (unsigned long)index >= (unsigned long)length ) {
            vsdkThrowIndexOutOfBounds(index, length);
        }
        return index;
    }
};

#endif
