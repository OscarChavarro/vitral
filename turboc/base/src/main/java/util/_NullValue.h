#ifndef __NULL_VALUE__
#define __NULL_VALUE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
True when a value is the null of Java: a null pointer (internal to
`LinkedHashMap` and `Optional`). The values of any other type are not null.

C++ port note: the compilers that do not choose the version of the pointers
before the generic one (gcc 2.7.2, Turbo C++ 3.0) take no value as null.
*/
#if defined(__TURBOC__) || (defined(__GNUC__) && __GNUC__ < 3)
template <class T> BOOLEAN
vsdkIsNull(T)
{
    return FALSE;
}
#else
template <class T> inline BOOLEAN
vsdkIsNull(const T &)
{
    return FALSE;
}

/// BORROW: `valueRef`: only its address is used; never deleted here.
template <class T> inline BOOLEAN
vsdkIsNull(T *const &valueRef)
{
    return valueRef == NULL;
}
#endif

#endif
