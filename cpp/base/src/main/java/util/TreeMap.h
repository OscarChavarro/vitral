#ifndef __JAVA_TREE_MAP__
#define __JAVA_TREE_MAP__

#include "java/lang/Object.h"
#include "java/util/ArrayList.h"
#include "java/util/TreeSet.h"
#include "java/util/_TreeMapEntry.h"

namespace java {

/**
Emulation of `java.util.TreeMap`: the entries are kept sorted by key, using
the natural order of the keys (`compareTo`, or `operator<` for the
primitive types); `keySet()` and `values()` give them in that order. Each entry is allocated on its own, so the value pointers
returned by `get` and `putIfAbsent` stay valid while their key is not removed.
A value that is a null pointer is the null of Java.
*/
template <class K, class V>
class TreeMap : public Object {
  private:
    /// OWN: elements deleted in `clear`, called by the destructor, and in `remove`.
    ArrayList<_TreeMapEntry<K, V> *> entries;

    long lowerBound(const K &key) const;
    long indexOf(const K &key) const;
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

    void clear();
    long size() const;
    bool isEmpty() const;

    bool containsKey(const K &key) const;

    /**
    @return the value of the key, or nullptr when the key is not present
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *get(const K &key);
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return true if the key was not present before
    */
    bool put(const K &key, const V &value);

    /**
    As Java `TreeMap.putIfAbsent`: when the key is not present, or its value
    is a null pointer, puts the given value.
    @return the value that the key had, or null when the given value was put
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *putIfAbsent(const K &key, const V &value);

    /**
    @return true if the key was present
    */
    bool remove(const K &key);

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
};

}

#endif
