#ifndef __JAVA_HASH_SET_ITERATOR__
#define __JAVA_HASH_SET_ITERATOR__

#include "java/lang/IllegalStateException.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/HashMap.h"
#include "java/util/NoSuchElementException.h"

namespace java {

/**
The iterator of `HashSet` (internal to it), with the methods of Java
`Iterator`: the keys of its map, in the order of the table.
*/
template <class E>
class _HashSetIterator {
  private:
    using Entry = _HashMapEntry<E, bool>;

    /// BORROW: map of the set; must outlive this iterator; never deleted here.
    HashMap<E, bool> *mapRef;
    /// ARENA: entry that `next` gives, or null; owned by the map.
    const Entry *followingRef;
    /// ARENA: entry that `next` gave, or null once removed; owned by the map.
    const Entry *currentRef;
    int expectedModificationCount;

    void
    checkModifications() const
    {
        if ( mapRef->_getModificationCount() != expectedModificationCount ) {
            throw ConcurrentModificationException();
        }
    }

  public:
    explicit _HashSetIterator(const HashMap<E, bool> &map):
        mapRef(const_cast<HashMap<E, bool> *>(&map)),
        followingRef(map._getFirst()),
        currentRef(nullptr),
        expectedModificationCount(map._getModificationCount())
    {
    }

    bool hasNext() const { return followingRef != nullptr; }

    /**
    @throws ConcurrentModificationException when an element was added or
    removed after this iterator was made, and not by its `remove`
    @throws NoSuchElementException when there is no next element
    */
    const E &
    next()
    {
        checkModifications();
        if ( followingRef == nullptr ) {
            throw NoSuchElementException();
        }
        currentRef = followingRef;
        followingRef = mapRef->_getFollowing(followingRef);
        return currentRef->getKey();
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
        if ( currentRef == nullptr ) {
            throw IllegalStateException();
        }
        checkModifications();
        const E element = currentRef->getKey();
        currentRef = nullptr;
        mapRef->remove(element);
        expectedModificationCount = mapRef->_getModificationCount();
    }
};

}

#endif
