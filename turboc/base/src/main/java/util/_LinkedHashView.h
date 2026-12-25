#ifndef __LINKED_HASH_VIEW__
#define __LINKED_HASH_VIEW__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_LinkedHashIterator.h"
#include "java/util/_LinkedHashTable.h"

/**
The collections that `LinkedHashMap` gives (internal to it), as the ones of
Java: views of the map and not copies. The derived classes have `iterator`.
*/
template <class K, class V>
class _LinkedHashView {
  protected:
    /// BORROW: table of the map; must outlive this view; never deleted here.
    const _LinkedHashTable<K, V> *tableRef;

  public:
    explicit _LinkedHashView(const _LinkedHashTable<K, V> &table): tableRef(&table) {}

    long size() const { return tableRef->size(); }
    BOOLEAN isEmpty() const { return tableRef->size() == 0; }
};

/**
The result of `LinkedHashMap.entrySet()` (internal to it).
*/
template <class K, class V>
class _LinkedEntrySet : public _LinkedHashView<K, V> {
  public:
    explicit _LinkedEntrySet(const _LinkedHashTable<K, V> &table):
        _LinkedHashView<K, V>(table)
    {
    }

    _LinkedEntryIterator<K, V> iterator() const
    {
        return _LinkedEntryIterator<K, V>(*this->tableRef);
    }
};

/**
The result of `LinkedHashMap.keySet()` (internal to it).
*/
template <class K, class V>
class _LinkedKeySet : public _LinkedHashView<K, V> {
  public:
    explicit _LinkedKeySet(const _LinkedHashTable<K, V> &table):
        _LinkedHashView<K, V>(table)
    {
    }

    _LinkedKeyIterator<K, V> iterator() const
    {
        return _LinkedKeyIterator<K, V>(*this->tableRef);
    }
};

/**
The result of `LinkedHashMap.values()` (internal to it).
*/
template <class K, class V>
class _LinkedValues : public _LinkedHashView<K, V> {
  public:
    explicit _LinkedValues(const _LinkedHashTable<K, V> &table):
        _LinkedHashView<K, V>(table)
    {
    }

    _LinkedValueIterator<K, V> iterator() const
    {
        return _LinkedValueIterator<K, V>(*this->tableRef);
    }
};

#endif
