#ifndef __JAVA_LINKED_HASH_ITERATOR__
#define __JAVA_LINKED_HASH_ITERATOR__

#include "java/lang/IllegalStateException.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/_LinkedHashTable.h"

namespace java {

/**
The iterator of `LinkedHashSet` and of the views of `LinkedHashMap` (internal
to them), with the methods of Java `Iterator`: the entries in the order of
insertion. `View` chooses what it gives of each one: the entry, its key or its
value (see `_LinkedHashView.h`).
*/
template <class K, class V, class View>
class _LinkedHashIterator {
  private:
    using Entry = _LinkedHashMapEntry<K, V>;

    /// BORROW: table of the collection; must outlive this iterator; never deleted here.
    _LinkedHashTable<K, V> *tableRef;
    /// ARENA: entry that `next` gives, or null; owned by the table.
    Entry *followingRef;
    /// ARENA: entry that `next` gave, or null once removed; owned by the table.
    Entry *currentRef;
    int expectedModificationCount;

    void
    checkModifications() const
    {
        if ( tableRef->getModificationCount() != expectedModificationCount ) {
            throw ConcurrentModificationException();
        }
    }

  public:
    explicit _LinkedHashIterator(const _LinkedHashTable<K, V> &table):
        tableRef(const_cast<_LinkedHashTable<K, V> *>(&table)),
        followingRef(table.getFirst()),
        currentRef(nullptr),
        expectedModificationCount(table.getModificationCount())
    {
    }

    bool hasNext() const { return followingRef != nullptr; }

    /**
    @throws ConcurrentModificationException when a key was added or removed
    after this iterator was made, and not by its `remove`
    @throws NoSuchElementException when there is no next element
    */
    typename View::Result
    next()
    {
        checkModifications();
        if ( followingRef == nullptr ) {
            throw NoSuchElementException();
        }
        currentRef = followingRef;
        followingRef = followingRef->_getAfter();
        return View::of(*currentRef);
    }

    /**
    Removes from the collection the element that `next` gave.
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
        tableRef->removeEntry(currentRef);
        currentRef = nullptr;
        expectedModificationCount = tableRef->getModificationCount();
    }
};

}

#endif
