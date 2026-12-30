#ifndef __TREE_MAP_TXX__
#define __TREE_MAP_TXX__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.h"
#include "java/util/TreeSet.h"
#include "java/util/_NullValue.h"
#include "java/util/Comparator.h"

template <class K, class V>
void
TreeMap<K, V>::copyFrom(const TreeMap<K, V> &other)
{
    /// ARENA: entry of the other map; valid in this function.
    const _TreeMapNode *nodeRef = other.tree.getFirst();
    while ( nodeRef != NULL ) {
        /// ARENA: as `nodeRef`.
        const Entry *entryRef = (const Entry *)nodeRef;
        _addLast(entryRef->getKey(), entryRef->getValue());
        nodeRef = _RedBlackTree::getFollowing(nodeRef);
    }
}

template <class K, class V>
void
TreeMap<K, V>::_addLast(const K &key, const V &value)
{
    /// OWN: handed to `tree`; deleted in `TreeMap::clear` or `TreeMap::remove`.
    Entry *entry = new Entry(key, value);
    if ( entry == NULL ) {
        return;
    }
    tree.add(entry, tree.getLast(), FALSE);
}

/**
@return the entry with the key, or null when it is not in the map. Then
`parentRef` and `isLeft` give the empty place where it goes.
*/
template <class K, class V>
_TreeMapEntry<K, V> *
TreeMap<K, V>::findPlace(const K &key, _TreeMapNode *&parentRef, BOOLEAN &isLeft) const
{
    /// ARENA: first entry whose key is not less than `key`, or null; valid in this function.
    Entry *candidateRef = NULL;
    /// ARENA: entry of the way down; valid in this function.
    _TreeMapNode *currentRef = tree.getRoot();
    parentRef = NULL;
    isLeft = FALSE;
    while ( currentRef != NULL ) {
        parentRef = currentRef;
        isLeft = !_naturalOrderLess(((const Entry *)currentRef)->getKey(), key);
        if ( isLeft ) {
            candidateRef = (Entry *)currentRef;
        }
        currentRef = currentRef->getChild(isLeft);
    }
    if ( candidateRef != NULL && !_naturalOrderLess(key, candidateRef->getKey()) ) {
        return candidateRef;
    }
    return NULL;
}

template <class K, class V>
_TreeMapEntry<K, V> *
TreeMap<K, V>::findEntry(const K &key) const
{
    /// ARENA: place of the key, not used here; valid in this function.
    _TreeMapNode *parentRef;
    BOOLEAN isLeft;
    return findPlace(key, parentRef, isLeft);
}

template <class K, class V>
void
TreeMap<K, V>::clear()
{
    /// ARENA: place where `takeLeaf` continues; valid in this function.
    _TreeMapNode *cursorRef = NULL;
    /// OWN: taken from `tree` and deleted in this function.
    _TreeMapNode *node = tree.takeLeaf(cursorRef);
    while ( node != NULL ) {
        delete (Entry *)node;
        node = tree.takeLeaf(cursorRef);
    }
}

template <class K, class V>
long
TreeMap<K, V>::size() const
{
    return tree.getElementCount();
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::isEmpty() const
{
    return tree.getElementCount() == 0;
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::containsKey(const K &key) const
{
    return findEntry(key) != NULL;
}

template <class K, class V>
V *
TreeMap<K, V>::get(const K &key)
{
    /// ARENA: entry of this map; valid in this function.
    Entry *entryRef = findEntry(key);
    return entryRef == NULL ? NULL : &entryRef->getValue();
}

template <class K, class V>
const V *
TreeMap<K, V>::get(const K &key) const
{
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = findEntry(key);
    return entryRef == NULL ? NULL : &entryRef->getValue();
}

template <class K, class V>
V
TreeMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const
{
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = findEntry(key);
    if ( entryRef == NULL ) {
        return defaultValue;
    }
    return entryRef->getValue();
}

template <class K, class V>
Optional<V>
TreeMap<K, V>::put(const K &key, const V &value)
{
    /// ARENA: entry above the place of the key, or null; valid in this function.
    _TreeMapNode *parentRef;
    BOOLEAN isLeft;
    /// ARENA: entry with the key, or null; valid in this function.
    Entry *presentRef = findPlace(key, parentRef, isLeft);
    if ( presentRef != NULL ) {
        Optional<V> previous = Optional<V>::ofNullable(&presentRef->getValue());
        presentRef->setValue(value);
        return previous;
    }
    /// OWN: handed to `tree`; deleted in `TreeMap::clear` or `TreeMap::remove`.
    Entry *entry = new Entry(key, value);
    if ( entry == NULL ) {
        return Optional<V>();
    }
    tree.add(entry, parentRef, isLeft);
    return Optional<V>();
}

template <class K, class V>
V *
TreeMap<K, V>::putIfAbsent(const K &key, const V &value)
{
    /// ARENA: entry above the place of the key, or null; valid in this function.
    _TreeMapNode *parentRef;
    BOOLEAN isLeft;
    /// ARENA: entry with the key, or null; valid in this function.
    Entry *presentRef = findPlace(key, parentRef, isLeft);
    if ( presentRef != NULL ) {
        if ( vsdkIsNull(presentRef->getValue()) ) {
            presentRef->setValue(value);
            return NULL;
        }
        return &presentRef->getValue();
    }
    /// OWN: handed to `tree`; deleted in `TreeMap::clear` or `TreeMap::remove`.
    Entry *entry = new Entry(key, value);
    if ( entry == NULL ) {
        return NULL;
    }
    tree.add(entry, parentRef, isLeft);
    return NULL;
}

template <class K, class V>
Optional<V>
TreeMap<K, V>::remove(const K &key)
{
    /// OWN: taken from `tree` and deleted in this function.
    Entry *entry = findEntry(key);
    if ( entry == NULL ) {
        return Optional<V>();
    }
    tree.remove(entry);
    Optional<V> previous = Optional<V>::ofNullable(&entry->getValue());
    delete entry;
    return previous;
}

template <class K, class V>
TreeSet<K>
TreeMap<K, V>::keySet() const
{
    TreeSet<K> keys;
    /// ARENA: entry of this map; valid in this function.
    const _TreeMapNode *nodeRef = tree.getFirst();
    while ( nodeRef != NULL ) {
        keys._addLast(((const Entry *)nodeRef)->getKey());
        nodeRef = _RedBlackTree::getFollowing(nodeRef);
    }
    return keys;
}

template <class K, class V>
ArrayList<V>
TreeMap<K, V>::values() const
{
    ArrayList<V> result;
    result.ensureCapacity(tree.getElementCount());
    /// ARENA: entry of this map; valid in this function.
    const _TreeMapNode *nodeRef = tree.getFirst();
    while ( nodeRef != NULL ) {
        result.add(((const Entry *)nodeRef)->getValue());
        nodeRef = _RedBlackTree::getFollowing(nodeRef);
    }
    return result;
}

#endif
