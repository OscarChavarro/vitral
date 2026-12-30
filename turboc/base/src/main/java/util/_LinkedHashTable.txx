#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_LinkedHashTable.h"

/**
The hash of the key, with its high bits also in the low ones, which choose the
bucket.
*/
template <class K, class V>
long
_LinkedHashTable<K, V>::spreadHash(const K &key) {
    const unsigned long hash = ((unsigned long)Objects<K>::hashCode(key)) & 0xFFFFFFFFUL;
    return vsdkJavaInt(hash ^ (hash >> 16));
}

template <class K, class V>
_HashMapNode *
_LinkedHashTable<K, V>::findInTree(_HashMapNode *rootRef, long hash, const K &key) {
    /// ARENA: entry of the tree; valid in this function.
    _HashMapNode *currentRef = rootRef;
    while ( currentRef != NULL ) {
        if ( hash != currentRef->getHash() ) {
            currentRef = currentRef->getTree()->getChild(hash < currentRef->getHash());
            continue;
        }
        const K &currentKey = ((const _LinkedHashMapEntry<K, V> *)currentRef)->getKey();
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
_LinkedHashTable<K, V>::findNode(long hash, const K &key) const {
    /// ARENA: entry of a bucket of this table; valid in this function.
    _HashMapNode *currentRef = table.getBucketOf(hash);
    if ( currentRef != NULL && currentRef->getTree() != NULL ) {
        return findInTree(_HashMapTable::rootOf(currentRef), hash, key);
    }
    while ( currentRef != NULL ) {
        if ( currentRef->getHash() == hash &&
             Objects<K>::equals(((const _LinkedHashMapEntry<K, V> *)currentRef)->getKey(), key) ) {
            return currentRef;
        }
        currentRef = currentRef->getNext();
    }
    return NULL;
}

template <class K, class V>
void
_LinkedHashTable<K, V>::addAll(const _LinkedHashTable<K, V> &other) {
    BOOLEAN isNew = FALSE;
    /// ARENA: entry of the other table, which owns it; valid in this function.
    const _LinkedHashMapEntry<K, V> *currentRef = other.getFirst();
    while ( currentRef != NULL ) {
        findOrAdd(currentRef->getKey(), currentRef->getValue(), isNew);
        currentRef = currentRef->getAfter();
    }
}

template <class K, class V>
_LinkedHashMapEntry<K, V> *
_LinkedHashTable<K, V>::find(const K &key) const {
    return (_LinkedHashMapEntry<K, V> *)findNode(spreadHash(key), key);
}

template <class K, class V>
_LinkedHashMapEntry<K, V> *
_LinkedHashTable<K, V>::findOrAdd(const K &key, const V &value, BOOLEAN &isNew) {
    const long hash = spreadHash(key);
    isNew = FALSE;
    /// ARENA: entry with the key, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *foundRef = (_LinkedHashMapEntry<K, V> *)findNode(hash, key);
    if ( foundRef != NULL ) {
        return foundRef;
    }
    if ( !table.prepare() ) {
        return NULL;
    }

    /// OWN: handed to `table`; deleted in `clear` or `removeEntry`.
    _LinkedHashMapEntry<K, V> *entry = new _LinkedHashMapEntry<K, V>(hash, key, value);
    if ( entry == NULL ) {
        return NULL;
    }
    table.add(entry);
    entry->setBefore(lastRef);
    if ( lastRef == NULL ) {
        firstRef = entry;
    }
    else {
        lastRef->setAfter(entry);
    }
    lastRef = entry;
    modificationCount++;
    isNew = TRUE;
    return entry;
}

template <class K, class V>
BOOLEAN
_LinkedHashTable<K, V>::remove(const K &key) {
    /// ARENA: entry with the key, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = find(key);
    if ( entryRef == NULL ) {
        return FALSE;
    }
    removeEntry(entryRef);
    return TRUE;
}

/// ARENA: `entryRef`: entry of this table, deleted here.
template <class K, class V>
void
_LinkedHashTable<K, V>::removeEntry(_LinkedHashMapEntry<K, V> *entryRef) {
    /// ARENA: neighbor in the order of insertion, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *beforeRef = entryRef->getBefore();
    /// ARENA: neighbor in the order of insertion, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *afterRef = entryRef->getAfter();
    if ( beforeRef == NULL ) {
        firstRef = afterRef;
    }
    else {
        beforeRef->setAfter(afterRef);
    }
    if ( afterRef == NULL ) {
        lastRef = beforeRef;
    }
    else {
        afterRef->setBefore(beforeRef);
    }
    table.remove(entryRef, TRUE);
    modificationCount++;
    delete entryRef;
}

template <class K, class V>
void
_LinkedHashTable<K, V>::clear() {
    /// OWN: entry of this table; deleted in this loop.
    _LinkedHashMapEntry<K, V> *current = firstRef;
    while ( current != NULL ) {
        /// OWN: next entry; deleted in the next turn of the loop.
        _LinkedHashMapEntry<K, V> *after = current->getAfter();
        delete current;
        current = after;
    }
    table.empty();
    firstRef = NULL;
    lastRef = NULL;
    modificationCount++;
}
