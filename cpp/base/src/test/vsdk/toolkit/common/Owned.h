#ifndef __OWNED__
#define __OWNED__

#include <memory>
#include <string>
#include "java/lang/String.h"

/**
Many methods that in Java return a new object give in C++ a pointer that the
caller deletes. These functions leave the tests with values.
*/

/// @return a copy of the object, which is deleted
template <class T>
T take(T *owned)
{
    const std::unique_ptr<T> holder(owned);
    return *owned;
}

/// @return the text of an object whose `toString` creates a string
template <class T>
std::string text(const T &object)
{
    return take(object.toString()).c_str();
}

/// The same for an object that was created for the caller, which is deleted
template <class T>
std::string text(T *owned)
{
    const std::unique_ptr<T> holder(owned);
    return text(*owned);
}

#endif
