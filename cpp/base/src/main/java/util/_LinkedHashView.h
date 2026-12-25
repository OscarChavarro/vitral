#ifndef __JAVA_LINKED_HASH_VIEW__
#define __JAVA_LINKED_HASH_VIEW__

#include "java/util/_LinkedHashIterator.h"

namespace java {

/**
What `LinkedHashMap.entrySet` gives of an entry (internal to it).
*/
template <class K, class V>
class _LinkedHashEntryOf {
  public:
    using Result = _LinkedHashMapEntry<K, V> &;
    static Result of(_LinkedHashMapEntry<K, V> &entry) { return entry; }
};

/**
What `LinkedHashMap.entrySet` of a constant map gives of an entry (internal to
it).
*/
template <class K, class V>
class _LinkedHashConstantEntryOf {
  public:
    using Result = const _LinkedHashMapEntry<K, V> &;
    static Result of(const _LinkedHashMapEntry<K, V> &entry) { return entry; }
};

/**
What `LinkedHashMap.keySet` and `LinkedHashSet` give of an entry (internal to
them).
*/
template <class K, class V>
class _LinkedHashKeyOf {
  public:
    using Result = const K &;
    static Result of(const _LinkedHashMapEntry<K, V> &entry) { return entry.getKey(); }
};

/**
What `LinkedHashMap.values` gives of an entry (internal to it).
*/
template <class K, class V>
class _LinkedHashValueOf {
  public:
    using Result = V &;
    static Result of(_LinkedHashMapEntry<K, V> &entry) { return entry.getValue(); }
};

/**
A collection over the entries of a `LinkedHashMap`, as the ones of Java: a view
of the map and not a copy (internal to it).
*/
template <class K, class V, class View>
class _LinkedHashView {
  private:
    /// BORROW: table of the map; must outlive this view; never deleted here.
    const _LinkedHashTable<K, V> *tableRef;

  public:
    explicit _LinkedHashView(const _LinkedHashTable<K, V> &table): tableRef(&table) {}

    long size() const { return tableRef->size(); }
    bool isEmpty() const { return tableRef->size() == 0; }

    _LinkedHashIterator<K, V, View>
    iterator() const
    {
        return _LinkedHashIterator<K, V, View>(*tableRef);
    }
};

}

#endif
