#ifndef __LINKED_HASH_MAP__
#define __LINKED_HASH_MAP__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Map.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/Objects.h"
#include "java/util/Optional.h"
#include "java/util/_LinkedHashTable.h"
#include "java/util/_LinkedHashView.h"
#include "java/util/_NullValue.h"
#include "java/util/function/Function.h"

/**
Emulation of `java.util.LinkedHashMap`: a hash table whose entries are given
in the order in which their keys were first inserted; putting a key that is
present does not change its place. The class of a key must declare
`vsdkEquals` and `vsdkHashCode`, as in `HashMap`.

C++ port notes: `get`, `putIfAbsent` and `computeIfAbsent` give a pointer to
the value, null when Java gives null. An entry does not move while its key is
in the map. `put` and `remove` give a copy of the previous value in an
`Optional`. A value that is a null pointer is the null of Java (see
`_NullValue.h`). The order of access of Java (`removeEldestEntry`) is not here.
*/
template <class K, class V>
class LinkedHashMap: public Map<K, V> {
  private:
    _LinkedHashTable<K, V> table;

  public:
    LinkedHashMap(): table() {}

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit LinkedHashMap(long initialCapacity): table(initialCapacity) {}

    LinkedHashMap(const LinkedHashMap<K, V> &other): Map<K, V>(), table(other.table) {}

    ~LinkedHashMap() {}

    LinkedHashMap<K, V> &operator=(const LinkedHashMap<K, V> &other)
    {
        table = other.table;
        return *this;
    }

    /**
    As Java, the table keeps its capacity.
    */
    void clear() { table.clear(); }
    long size() const { return table.size(); }
    BOOLEAN isEmpty() const { return table.size() == 0; }

    BOOLEAN containsKey(const K &key) const { return table.find(key) != NULL; }

    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *get(const K &key);
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> put(const K &key, const V &value);

    /**
    Puts the value only when the key is not present, or when its value is a
    null pointer.
    @return the value that the key has and keeps, or null when the given one
    was put (Java: the previous value, or null)
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *putIfAbsent(const K &key, const V &value);

    /**
    When the key is not present, or its value is a null pointer, puts the
    value that `mappingFunction` gives for the key, if it is not a null
    pointer. The function must not change this map.
    @return the value of the key, the one that it had or the new one, or null
    when the function gives a null pointer
    @throws ConcurrentModificationException when the function changed this map
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *computeIfAbsent(const K &key, Function<K, V> &mappingFunction);

    void putAll(const LinkedHashMap<K, V> &other);

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> remove(const K &key);

    /**
    @return the entries, in the order of insertion: a view of the map, as in
    Java
    */
    _LinkedEntrySet<K, V> entrySet() const { return _LinkedEntrySet<K, V>(table); }

    /**
    @return the keys, in the order of insertion: a view of the map, as in Java
    */
    _LinkedKeySet<K, V> keySet() const { return _LinkedKeySet<K, V>(table); }

    /**
    @return the values, in the order of insertion of their keys: a view of the
    map, as in Java
    */
    _LinkedValues<K, V> values() const { return _LinkedValues<K, V>(table); }

    /**
    As Java `Map.equals`: the same keys, with equal values, in any order.
    */
    BOOLEAN equals(const LinkedHashMap<K, V> &other) const;

    /**
    As Java `Map.hashCode`: the sum of the ones of the entries.
    @return a number of 32 bits (see `Objects`)
    */
    long hashCode() const;
};

#include "java/util/LinkedHashMap.txx"

#endif
