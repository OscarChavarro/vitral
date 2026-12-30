#ifndef __ITERATOR__
#define __ITERATOR__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/util/NoSuchElementException.h"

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
        sourceRef(NULL),
        cursor(0),
        sizeOf(NULL),
        elementAt(NULL),
        placeRef(NULL),
        nextFrom(NULL)
    {
    }

  public:
    BOOLEAN hasNext() const
    {
        return sourceRef != NULL && cursor < (*sizeOf)(sourceRef);
    }

    /**
    @throws NoSuchElementException when there is no next element
    */
    const E &next()
    {
        if ( !hasNext() ) {
            throw NoSuchElementException();
        }
        const long index = cursor++;
        if ( nextFrom != NULL ) {
            return (*nextFrom)(placeRef);
        }
        return (*elementAt)(sourceRef, index);
    }

    /**
    As Java's default `Iterator.remove`.
    @throws UnsupportedOperationException always
    */
    void remove()
    {
        throw UnsupportedOperationException("remove");
    }
};

/**
The traversal of a collection (internal to the collections), from the
functions that give its size and its elements.

C++ port note: legacy compilers do not take a class local to a member of a
class template, so the collections share this one.
*/
template <class E>
class _CollectionIterator : public Iterator<E> {
  public:
    /// BORROW: `collectionRef`: valid during the call; never deleted here.
    _CollectionIterator(const void *collectionRef,
                        long (*inSizeOf)(const void *sourceRef),
                        const E &(*inElementAt)(const void *sourceRef, long index))
    {
        this->sourceRef = collectionRef;
        this->sizeOf = inSizeOf;
        this->elementAt = inElementAt;
    }

    /// BORROW: `collectionRef`: valid during the call; never deleted here.
    /// ARENA: `firstRef`: place of the first element, or null.
    _CollectionIterator(const void *collectionRef,
                        long (*inSizeOf)(const void *sourceRef),
                        const void *firstRef,
                        const E &(*inNextFrom)(const void *&placeRef))
    {
        this->sourceRef = collectionRef;
        this->sizeOf = inSizeOf;
        this->placeRef = firstRef;
        this->nextFrom = inNextFrom;
    }
};

#endif
