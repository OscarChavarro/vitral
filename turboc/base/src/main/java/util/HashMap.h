#ifndef __HASH_MAP__
#define __HASH_MAP__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Map.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/Objects.h"
#include "java/util/Optional.h"
#include "java/util/_HashMapEntry.h"
#include "java/util/_HashMapTable.h"

/**
Emulation of `java.util.HashMap` that follows the table of JDK 17 (see
`_HashMapTable`): buckets chosen by `Objects::hashCode` of the key (the class
of a key must declare `vsdkEquals` and `vsdkHashCode`, see `Objects.h`). So
`keySet` and `values` give the order of a Java program when the hash of the
keys does not come from their address.

C++ port notes: `get` gives a pointer to the value, null when the key is
absent. An entry does not move while its key is in the map. `put` and
`remove` give a copy of the previous value in an `Optional`. The keys and
the values have a default constructor, as the elements of any `ArrayList`:
the legacy compilers instantiate `keySet` and `values` for every map.
*/
template <class K, class V>
class HashMap: public Map<K, V> {
  private:
    typedef _HashMapEntry<K, V> Entry;

    /// OWN: its entries are deleted in `clear` and `remove`.
    _HashMapTable table;

    static long spreadHash(const K &key);
    /// ARENA: `rootRef`: entry of a tree of this map, or null. Return: as it.
    static _HashMapNode *findInTree(_HashMapNode *rootRef, long hash, const K &key);
    /// ARENA (return): entry of this map with the key, or null; valid until its key is removed.
    _HashMapNode *findEntry(long hash, const K &key) const;
    void putAll(const HashMap &other);

    /// ARENA: `aRef`, `bRef`: entries of this map.
    static int compareEntries(const _HashMapNode *aRef, const _HashMapNode *bRef)
    {
        return vsdkCompareKeys(((const Entry *)aRef)->getKey(), ((const Entry *)bRef)->getKey());
    }

  public:
    // C++ port note: the constructors, the assignment and the destructor
    // are defined in the class body, calling members defined out of it: gcc
    // 2.7.2 does not instantiate the out of class ones when they are only
    // used by the members it synthesizes (as ArrayList)
    HashMap():
        table(compareEntries)
    {
    }

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit HashMap(long initialCapacity):
        table(compareEntries)
    {
        table.setInitialCapacity(initialCapacity);
    }

    HashMap(const HashMap &other):
        Map<K, V>(),
        table(compareEntries)
    {
        putAll(other);
    }

    ~HashMap()
    {
        clear();
    }

    /**
    The same map as `new HashMap(other)` in Java.
    */
    HashMap &operator=(const HashMap &other)
    {
        if ( this != &other ) {
            clear();
            table.discard();
            putAll(other);
        }
        return *this;
    }

    /**
    As Java, the table keeps its capacity.
    */
    void clear();
    long size() const;
    BOOLEAN isEmpty() const;

    BOOLEAN containsKey(const K &key) const;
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
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V> remove(const K &key);

    /**
    @return copy of the keys, in the iteration order of Java's `keySet`
    */
    ArrayList<K> keySet() const;
    /**
    @return copy of the values, in the iteration order of Java's `values`
    */
    ArrayList<V> values() const;

    /**
    @return the table (internal to the iterator of `HashSet`)
    */
    const _HashMapTable &_getTable() const { return table; }

    /**
    Removes an entry without changing the order of the other ones (internal
    to the iterator of `HashSet`).
    */
    /// ARENA: `nodeRef`: entry of this map; deleted here.
    void _removeInIteration(const _HashMapNode *nodeRef);
};

#include "java/util/HashMap.txx"

#endif
