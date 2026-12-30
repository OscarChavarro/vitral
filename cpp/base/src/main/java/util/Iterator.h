#ifndef __JAVA_ITERATOR__
#define __JAVA_ITERATOR__

#include "java/lang/UnsupportedOperationException.h"
#include "java/util/NoSuchElementException.h"

namespace java {

/**
Emulation of `java.util.Iterator`: a traversal of a collection, given by
its `iterator()`. As in Java, the collection must not change while it is
traversed.

The traversal is given by the collection through the protected fields, so that
every collection returns the same type: an index over its elements
(`elementAt`), or a place that goes from one to the next (`nextFrom`).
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
    /// ARENA: next element of a collection whose elements are linked, or null.
    const void *placeRef;
    const E &(*nextFrom)(const void *&placeRef);

    Iterator() :
        sourceRef(nullptr),
        cursor(0),
        sizeOf(nullptr),
        elementAt(nullptr),
        placeRef(nullptr),
        nextFrom(nullptr)
    {
    }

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
        const long index = cursor++;
        if ( nextFrom != nullptr ) {
            return nextFrom(placeRef);
        }
        return elementAt(sourceRef, index);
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
