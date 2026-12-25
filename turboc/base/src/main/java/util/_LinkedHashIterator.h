#ifndef __LINKED_HASH_ITERATOR__
#define __LINKED_HASH_ITERATOR__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/_LinkedHashTable.h"

/**
The iterators of `LinkedHashSet` and of the views of `LinkedHashMap` (internal
to them), as `LinkedHashIterator` of the JDK: the entries in the order of
insertion. The derived classes have `next`, which gives the entry, its key or
its value.
*/
template <class K, class V>
class _LinkedHashIterator {
  private:
    /// BORROW: table of the collection; must outlive this iterator; never deleted here.
    _LinkedHashTable<K, V> *tableRef;
    /// ARENA: entry that `next` gives, or null; owned by the table.
    _LinkedHashMapEntry<K, V> *followingRef;
    /// ARENA: entry that `next` gave, or null once removed; owned by the table.
    _LinkedHashMapEntry<K, V> *currentRef;
    long expectedModifications;

    void checkModifications() const
    {
        if ( tableRef->getModificationCount() != expectedModifications ) {
            throw ConcurrentModificationException();
        }
    }

  protected:
    /// ARENA (return): entry of the table, never null.
    _LinkedHashMapEntry<K, V> *nextEntry()
    {
        checkModifications();
        if ( followingRef == NULL ) {
            throw NoSuchElementException();
        }
        currentRef = followingRef;
        followingRef = followingRef->getAfter();
        return currentRef;
    }

  public:
    explicit _LinkedHashIterator(const _LinkedHashTable<K, V> &table):
        tableRef((_LinkedHashTable<K, V> *)&table),
        followingRef(table.getFirst()),
        currentRef(NULL),
        expectedModifications(table.getModificationCount())
    {
    }

    BOOLEAN hasNext() const { return followingRef != NULL; }

    /**
    Removes from the collection the element that `next` gave.
    @throws IllegalStateException when `next` was not called after the last
    `remove`
    @throws ConcurrentModificationException when a key was added or removed
    after this iterator was made, and not by this function
    */
    void remove()
    {
        if ( currentRef == NULL ) {
            throw IllegalStateException();
        }
        checkModifications();
        tableRef->removeEntry(currentRef);
        currentRef = NULL;
        expectedModifications = tableRef->getModificationCount();
    }
};

/**
The iterator of `LinkedHashMap.entrySet()` (internal to it).
*/
template <class K, class V>
class _LinkedEntryIterator : public _LinkedHashIterator<K, V> {
  public:
    explicit _LinkedEntryIterator(const _LinkedHashTable<K, V> &table):
        _LinkedHashIterator<K, V>(table)
    {
    }

    /**
    @throws ConcurrentModificationException when a key was added or removed
    after this iterator was made, and not by its `remove`
    @throws NoSuchElementException when there is no next element
    */
    _LinkedHashMapEntry<K, V> &next() { return *this->nextEntry(); }
};

/**
The iterator of `LinkedHashMap.keySet()` and of `LinkedHashSet` (internal to
them).
*/
template <class K, class V>
class _LinkedKeyIterator : public _LinkedHashIterator<K, V> {
  public:
    explicit _LinkedKeyIterator(const _LinkedHashTable<K, V> &table):
        _LinkedHashIterator<K, V>(table)
    {
    }

    /**
    As the one of `_LinkedEntryIterator`.
    */
    const K &next() { return this->nextEntry()->getKey(); }
};

/**
The iterator of `LinkedHashMap.values()` (internal to it).
*/
template <class K, class V>
class _LinkedValueIterator : public _LinkedHashIterator<K, V> {
  public:
    explicit _LinkedValueIterator(const _LinkedHashTable<K, V> &table):
        _LinkedHashIterator<K, V>(table)
    {
    }

    /**
    As the one of `_LinkedEntryIterator`.
    */
    V &next() { return this->nextEntry()->getValue(); }
};

#endif
