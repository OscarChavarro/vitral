#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

/**
The hash of the key, with its high bits also in the low ones, which choose the
bucket.
*/
template <class K, class V>
long
HashMap<K, V>::spreadHash(const K &key) {
    const unsigned long hash = ((unsigned long)Objects<K>::hashCode(key)) & 0xFFFFFFFFUL;
    return vsdkJavaInt(hash ^ (hash >> 16));
}

/**
Adds the entries of `other` to this map, still without a table.
*/
template <class K, class V>
void
HashMap<K, V>::putAll(const HashMap<K, V> &other) {
    table.setInitialCapacityFor(other.table.getElementCount());
    for ( long i = 0; i < other.table.getBucketCount(); i++ ) {
        /// ARENA: entry of a bucket of the other map, which owns it; valid in this loop.
        const Entry *currentRef = (const Entry *)other.table.getBucket(i);
        while ( currentRef != NULL ) {
            put(currentRef->getKey(), currentRef->getValue());
            currentRef = (const Entry *)currentRef->getNext();
        }
    }
}

template <class K, class V>
void
HashMap<K, V>::clear() {
    for ( long i = 0; i < table.getBucketCount(); i++ ) {
        /// OWN: entry of a bucket of this map; deleted in this loop.
        Entry *current = (Entry *)table.getBucket(i);
        while ( current != NULL ) {
            /// OWN: next entry of the bucket; deleted in the next turn of the loop.
            Entry *next = (Entry *)current->getNext();
            delete current;
            current = next;
        }
    }
    table.empty();
}

template <class K, class V>
long
HashMap<K, V>::size() const {
    return table.getElementCount();
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::isEmpty() const {
    return table.getElementCount() == 0;
}

template <class K, class V>
_HashMapNode *
HashMap<K, V>::findInTree(_HashMapNode *rootRef, long hash, const K &key) {
    /// ARENA: entry of the tree; valid in this function.
    _HashMapNode *currentRef = rootRef;
    while ( currentRef != NULL ) {
        if ( hash != currentRef->getHash() ) {
            currentRef = currentRef->getTree()->getChild(hash < currentRef->getHash());
            continue;
        }
        const K &currentKey = ((const Entry *)currentRef)->getKey();
        if ( Objects<K>::equals(currentKey, key) ) {
            return currentRef;
        }
        const int order = vsdkCompareKeys(key, currentKey);
        if ( order != 0 ) {
            currentRef = currentRef->getTree()->getChild(order < 0);
            continue;
        }
        // Without an order it can be on any side
        /// ARENA: entry found on the right side, or null; valid in this function.
        _HashMapNode *foundRef = findInTree(currentRef->getTree()->getChild(FALSE), hash, key);
        if ( foundRef != NULL ) {
            return foundRef;
        }
        currentRef = currentRef->getTree()->getChild(TRUE);
    }
    return NULL;
}

template <class K, class V>
_HashMapNode *
HashMap<K, V>::findEntry(long hash, const K &key) const {
    /// ARENA: entry of a bucket of this map; valid in this function.
    _HashMapNode *currentRef = table.getBucketOf(hash);
    if ( currentRef != NULL && currentRef->getTree() != NULL ) {
        return findInTree(_HashMapTable::rootOf(currentRef), hash, key);
    }
    while ( currentRef != NULL ) {
        if ( currentRef->getHash() == hash &&
             Objects<K>::equals(((const Entry *)currentRef)->getKey(), key) ) {
            return currentRef;
        }
        currentRef = currentRef->getNext();
    }
    return NULL;
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::containsKey(const K &key) const {
    return findEntry(spreadHash(key), key) != NULL;
}

template <class K, class V>
V *
HashMap<K, V>::get(const K &key) {
    /// ARENA: entry of this map; valid in this function.
    Entry *entryRef = (Entry *)findEntry(spreadHash(key), key);
    if ( entryRef == NULL ) {
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
const V *
HashMap<K, V>::get(const K &key) const {
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = (const Entry *)findEntry(spreadHash(key), key);
    if ( entryRef == NULL ) {
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
V
HashMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const {
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = (const Entry *)findEntry(spreadHash(key), key);
    if ( entryRef == NULL ) {
        return defaultValue;
    }
    return entryRef->getValue();
}

template <class K, class V>
Optional<V>
HashMap<K, V>::put(const K &key, const V &value) {
    const long hash = spreadHash(key);
    /// ARENA: entry with the key, or null; valid in this function.
    Entry *foundRef = (Entry *)findEntry(hash, key);
    if ( foundRef != NULL ) {
        Optional<V> previous = Optional<V>::ofNullable(&foundRef->getValue());
        foundRef->setValue(value);
        return previous;
    }
    if ( !table.prepare() ) {
        return Optional<V>();
    }

    /// OWN: handed to `table`; deleted in `HashMap::clear` or `HashMap::remove`.
    Entry *entry = new Entry(hash, key, value);
    if ( entry == NULL ) {
        return Optional<V>();
    }
    table.add(entry);
    return Optional<V>();
}

template <class K, class V>
Optional<V>
HashMap<K, V>::remove(const K &key) {
    /// OWN: taken from `table` and deleted in this function.
    Entry *entry = (Entry *)findEntry(spreadHash(key), key);
    if ( entry == NULL ) {
        return Optional<V>();
    }
    table.remove(entry, TRUE);
    Optional<V> previous = Optional<V>::ofNullable(&entry->getValue());
    delete entry;
    return previous;
}

template <class K, class V>
void
HashMap<K, V>::_removeInIteration(const _HashMapNode *nodeRef) {
    /// OWN: taken from `table` and deleted in this function.
    Entry *entry = (Entry *)nodeRef;
    table.remove(entry, FALSE);
    delete entry;
}

template <class K, class V>
ArrayList<K>
HashMap<K, V>::keySet() const {
    ArrayList<K> keys(table.getElementCount());
    for ( long i = 0; i < table.getBucketCount(); i++ ) {
        /// ARENA: entry of a bucket of this map; valid in this loop.
        const Entry *currentRef = (const Entry *)table.getBucket(i);
        while ( currentRef != NULL ) {
            keys.add(currentRef->getKey());
            currentRef = (const Entry *)currentRef->getNext();
        }
    }
    return keys;
}

template <class K, class V>
ArrayList<V>
HashMap<K, V>::values() const {
    ArrayList<V> list(table.getElementCount());
    for ( long i = 0; i < table.getBucketCount(); i++ ) {
        /// ARENA: entry of a bucket of this map; valid in this loop.
        const Entry *currentRef = (const Entry *)table.getBucket(i);
        while ( currentRef != NULL ) {
            list.add(currentRef->getValue());
            currentRef = (const Entry *)currentRef->getNext();
        }
    }
    return list;
}
