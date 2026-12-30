#ifndef __JAVA_TREE_MAP__
#define __JAVA_TREE_MAP__

#include "java/util/Optional.h"
#include "java/util/ArrayList.h"
#include "java/util/Map.h"
#include "java/util/_RedBlackTree.h"
#include "java/util/_TreeMapEntry.h"

namespace java {

// Not included here, as its header includes this one
template <class T>
class TreeSet;

/**
Emulation of `java.util.TreeMap`: a red-black tree whose
entries are sorted by key, using
the natural order of the keys (`compareTo`, or `operator<` for the
primitive types); `keySet()` and `values()` give them in that order. Each entry is allocated on its own, so the value pointers
returned by `get` and `putIfAbsent` stay valid while their key is not removed.
A value that is a null pointer is the null of Java.
*/
template <class K, class V>
class TreeMap final: public Map<K, V> {
  private:
    using Entry = _TreeMapEntry<K, V>;

    /// OWN: its entries are deleted in `clear`, called by the destructor, and in `remove`.
    _RedBlackTree tree;

    /// ARENA (return): entry of this map with the key, or null; valid until its key is removed.
    Entry *findEntry(const K &key) const;
    /// ARENA: `parentRef`: gives the entry above the empty place of the key, or null. Return: as in
    /// `findEntry`.
    Entry *findPlace(const K &key, _TreeMapNode *&parentRef, bool &isLeft) const;
    void copyFrom(const TreeMap &other);

    template <class T>
    static bool
    isNull(const T &)
    {
        return false;
    }

    /// BORROW: `valueRef`: only its address is used; never deleted here.
    template <class T>
    static bool
    isNull(T *const &valueRef)
    {
        return valueRef == nullptr;
    }

  public:
    TreeMap();
    TreeMap(const TreeMap &other);
    ~TreeMap();

    TreeMap &operator=(const TreeMap &other);

    void clear() override;
    long size() const override;
    bool isEmpty() const override;

    bool containsKey(const K &key) const override;

    /**
    @return the value of the key, or nullptr when the key is not present
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *get(const K &key) override;
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    const V *get(const K &key) const override;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> put(const K &key, const V &value) override;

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
    Optional<V> remove(const K &key) override;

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

}

#endif
