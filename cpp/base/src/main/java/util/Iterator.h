#ifndef __JAVA_ITERATOR__
#define __JAVA_ITERATOR__

#include "java/lang/UnsupportedOperationException.h"
#include "java/util/NoSuchElementException.h"

namespace java {

/**
Emulation of `java.util.Iterator`: a traversal of a collection, given by
its `iterator()`. As in Java, the collection must not change while it is
traversed.

The traversal is given by the collection through the protected fields (an
index over its elements), so that every collection returns the same type.
*/
template <class E>
class Iterator {
  protected:
    /// BORROW: collection that gave this iterator; must outlive it and not change meanwhile; never
    /// deleted here.
    const void *sourceRef;
    long cursor;
    long (*sizeOf)(const void *sourceRef);
    const E &(*elementAt)(const void *sourceRef, long index);

    Iterator() : sourceRef(nullptr), cursor(0), sizeOf(nullptr), elementAt(nullptr) {}

  public:
    bool
    hasNext() const
    {
        return sourceRef != nullptr && cursor < sizeOf(sourceRef);
    }

    /**
    @throws NoSuchElementException when there is no next element
    */
    const E &
    next()
    {
        if ( !hasNext() ) {
            throw NoSuchElementException();
        }
        return elementAt(sourceRef, cursor++);
    }

    /**
    As Java's default `Iterator.remove`.
    @throws UnsupportedOperationException always
    */
    void
    remove()
    {
        throw UnsupportedOperationException("remove");
    }
};

}

#endif
