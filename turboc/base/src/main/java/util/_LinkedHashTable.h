#ifndef __LINKED_HASH_TABLE__
#define __LINKED_HASH_TABLE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Objects.h"
#include "java/util/_HashMapTable.h"
#include "java/util/_LinkedHashMapEntry.h"

/**
The entries of a `LinkedHashMap` or a `LinkedHashSet` (internal to them): the
buckets of a `HashMap`, and the entries linked in the order of insertion.

C++ port note: the cpp port takes the entries from blocks; here each one is
allocated on its own, as the ones of `HashMap`.
*/
template <class K, class V>
class _LinkedHashTable {
  private:
    /// OWN: its entries are deleted in `clear` and `removeEntry`.
    _HashMapTable table;
    /// ARENA: first entry in the order of insertion, or null.
    _LinkedHashMapEntry<K, V> *firstRef;
    /// ARENA: last entry in the order of insertion, or null.
    _LinkedHashMapEntry<K, V> *lastRef;
    // As Java `HashMap.modCount`: with it, an iterator sees that the table changed
    long modificationCount;

    static long spreadHash(const K &key);
    /// ARENA: `rootRef`: entry of a tree of this table, or null. Return: as it.
    static _HashMapNode *findInTree(_HashMapNode *rootRef, long hash, const K &key);
    /// ARENA (return): entry of this table with the key, or null; valid until its key is removed.
    _HashMapNode *findNode(long hash, const K &key) const;
    void addAll(const _LinkedHashTable<K, V> &other);

    /// ARENA: `aRef`, `bRef`: entries of this table.
    static int compareEntries(const _HashMapNode *aRef, const _HashMapNode *bRef)
    {
        return vsdkCompareKeys(((const _LinkedHashMapEntry<K, V> *)aRef)->getKey(),
            ((const _LinkedHashMapEntry<K, V> *)bRef)->getKey());
    }

  public:
    // C++ port note: defined in the class body, see `HashMap`
    _LinkedHashTable():
        table(compareEntries),
        firstRef(NULL),
        lastRef(NULL),
        modificationCount(0)
    {
    }

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit _LinkedHashTable(long initialCapacity):
        table(compareEntries),
        firstRef(NULL),
        lastRef(NULL),
        modificationCount(0)
    {
        table.setInitialCapacity(initialCapacity);
    }

    _LinkedHashTable(const _LinkedHashTable<K, V> &other):
        table(compareEntries),
        firstRef(NULL),
        lastRef(NULL),
        modificationCount(0)
    {
        table.setInitialCapacityFor(other.size());
        addAll(other);
    }

    ~_LinkedHashTable()
    {
        clear();
    }

    _LinkedHashTable<K, V> &operator=(const _LinkedHashTable<K, V> &other)
    {
        if ( this != &other ) {
            clear();
            addAll(other);
        }
        return *this;
    }

    long size() const { return table.getElementCount(); }
    long getModificationCount() const { return modificationCount; }
    /// ARENA (return): first entry in the order of insertion, or null; valid until it is removed.
    _LinkedHashMapEntry<K, V> *getFirst() const { return firstRef; }

    /// ARENA (return): entry with the key, or null; valid until it is removed.
    _LinkedHashMapEntry<K, V> *find(const K &key) const;

    /**
    @param isNew receives true when the key was not in the table, and then it
    is added with the value
    @return the entry of the key (null only without memory, in Turbo C++ 3.0)
    */
    /// ARENA (return): entry of this table, or null; valid until it is removed.
    _LinkedHashMapEntry<K, V> *findOrAdd(const K &key, const V &value, BOOLEAN &isNew);

    /**
    @return true if the key was present
    */
    BOOLEAN remove(const K &key);

    /// ARENA: `entryRef`: entry of this table, deleted here.
    void removeEntry(_LinkedHashMapEntry<K, V> *entryRef);

    /**
    As Java, the table keeps its capacity.
    */
    void clear();
};

#include "java/util/_LinkedHashTable.txx"

#endif
