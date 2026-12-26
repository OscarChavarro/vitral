#ifndef __HASH_SET_ITERATOR__
#define __HASH_SET_ITERATOR__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/HashMap.h"
#include "java/util/NoSuchElementException.h"

/**
The iterator of `HashSet` (internal to it), with the methods of Java
`Iterator`: the keys of its map, in the order of the table.
*/
template <class E>
class _HashSetIterator {
  private:
    /// BORROW: map of the set; must outlive this iterator; never deleted here.
    HashMap<E, BOOLEAN> *mapRef;
    /// ARENA: entry that `next` gives, or null; owned by the map.
    const _HashMapNode *followingRef;
    /// ARENA: entry that `next` gave, or null once removed; owned by the map.
    const _HashMapNode *currentRef;
    long expectedModificationCount;

    void
    checkModifications() const
    {
        if ( mapRef->_getTable().getModificationCount() != expectedModificationCount ) {
            throw ConcurrentModificationException();
        }
    }

  public:
    explicit _HashSetIterator(const HashMap<E, BOOLEAN> &map):
        mapRef((HashMap<E, BOOLEAN> *)&map),
        followingRef(map._getTable().getFirst()),
        currentRef(NULL),
        expectedModificationCount(map._getTable().getModificationCount())
    {
    }

    BOOLEAN hasNext() const { return followingRef != NULL; }

    /**
    @throws ConcurrentModificationException when an element was added or
    removed after this iterator was made, and not by its `remove`
    @throws NoSuchElementException when there is no next element
    */
    const E &
    next()
    {
        checkModifications();
        if ( followingRef == NULL ) {
            throw NoSuchElementException();
        }
        currentRef = followingRef;
        followingRef = mapRef->_getTable().getFollowing(followingRef);
        return ((const _HashMapEntry<E, BOOLEAN> *)currentRef)->getKey();
    }

    /**
    Removes from the set the element that `next` gave.
    @throws IllegalStateException when `next` was not called after the last
    `remove`
    @throws ConcurrentModificationException as `next`
    */
    void
    remove()
    {
        if ( currentRef == NULL ) {
            throw IllegalStateException();
        }
        checkModifications();
        const E element = ((const _HashMapEntry<E, BOOLEAN> *)currentRef)->getKey();
        currentRef = NULL;
        mapRef->remove(element);
        expectedModificationCount = mapRef->_getTable().getModificationCount();
    }
};

#endif
