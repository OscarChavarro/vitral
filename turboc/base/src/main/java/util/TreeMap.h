#ifndef __TREE_MAP__
#define __TREE_MAP__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Map.h"
#include "java/util/ArrayList.h"
#include "java/util/Optional.h"
#include "java/util/_RedBlackTree.h"
#include "java/util/_TreeMapEntry.h"

// Not included here, as its header includes this one
template <class T>
class TreeSet;

/**
Emulation of `java.util.TreeMap`: a red-black tree whose
entries are sorted by key, using
the natural order of the keys (`compareTo`, or `operator<` for the
primitive types); `keySet()` and `values()` give them in that order. Each
entry is allocated on its own, so the value pointers returned by `get`
and `putIfAbsent` stay valid while their key is not removed. A value that is
a null pointer is the null of Java (see `_NullValue.h`).
*/
template <class K, class V>
class TreeMap: public Map<K, V> {
  private:
    typedef _TreeMapEntry<K, V> Entry;

    /// OWN: its entries are deleted in `clear`, called by the destructor, and in `remove`.
    _RedBlackTree tree;

    /// ARENA (return): entry of this map with the key, or null; valid until its key is removed.
    Entry *findEntry(const K &key) const;
    /// ARENA: `parentRef`: gives the entry above the empty place of the key, or null. Return: as in
    /// `findEntry`.
    Entry *findPlace(const K &key, _TreeMapNode *&parentRef, BOOLEAN &isLeft) const;
    void copyFrom(const TreeMap &other);

  public:
    // C++ port note: defined in the class body, calling members defined out
    // of it, as gcc 2.7.2 does not instantiate the out of class ones when
    // they are only used by the members it synthesizes
    TreeMap()
    {
    }

    TreeMap(const TreeMap &other) : Map<K, V>()
    {
        copyFrom(other);
    }

    ~TreeMap()
    {
        clear();
    }

    TreeMap &operator=(const TreeMap &other)
    {
        if ( this != &other ) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    void clear();
    long size() const;
    BOOLEAN isEmpty() const;

    BOOLEAN containsKey(const K &key) const;

    /**
    @return the value of the key, or NULL when the key is not present
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *get(const K &key);
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> put(const K &key, const V &value);

    /**
    As Java `TreeMap.putIfAbsent`: when the key is not present, or its value
    is a null pointer, puts the given value.
    @return the value that the key had, or null when the given value was put
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *putIfAbsent(const K &key, const V &value);

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> remove(const K &key);

    /**
    As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    of the keys (Java gives a view of the map).
    */
    TreeSet<K> keySet() const;

    /**
    As Java `TreeMap.values`: the values in the order of their keys.
    Deviation: a copy of the values (Java gives a view of the map).
    */
    ArrayList<V> values() const;

    /**
    @return the tree (internal to `TreeSet`)
    */
    const _RedBlackTree &_getTree() const { return tree; }

    /**
    Adds a key that is greater than all the other ones, without comparing it
    (internal to `TreeSet`).
    */
    void _addLast(const K &key, const V &value);
};

#include "java/util/TreeMap.txx"

#endif
