#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/LinkedHashMap.h"

template <class K, class V>
V *
LinkedHashMap<K, V>::get(const K &key) {
    /// ARENA: entry of this map, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = table.find(key);
    if ( entryRef == NULL ) {
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
const V *
LinkedHashMap<K, V>::get(const K &key) const {
    /// ARENA: entry of this map, or null; valid in this function.
    const _LinkedHashMapEntry<K, V> *entryRef = table.find(key);
    if ( entryRef == NULL ) {
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
V
LinkedHashMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const {
    /// ARENA: entry of this map, or null; valid in this function.
    const _LinkedHashMapEntry<K, V> *entryRef = table.find(key);
    if ( entryRef == NULL ) {
        return defaultValue;
    }
    return entryRef->getValue();
}

template <class K, class V>
Optional<V>
LinkedHashMap<K, V>::put(const K &key, const V &value) {
    BOOLEAN isNew = FALSE;
    /// ARENA: entry of this map, null only without memory; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = table.findOrAdd(key, value, isNew);
    if ( entryRef == NULL || isNew ) {
        return Optional<V>();
    }
    Optional<V> previous = Optional<V>::ofNullable(&entryRef->getValue());
    entryRef->setValue(value);
    return previous;
}

template <class K, class V>
Optional<V>
LinkedHashMap<K, V>::remove(const K &key) {
    /// ARENA: entry of this map, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = table.find(key);
    if ( entryRef == NULL ) {
        return Optional<V>();
    }
    Optional<V> previous = Optional<V>::ofNullable(&entryRef->getValue());
    table.removeEntry(entryRef);
    return previous;
}

template <class K, class V>
V *
LinkedHashMap<K, V>::putIfAbsent(const K &key, const V &value) {
    BOOLEAN isNew = FALSE;
    /// ARENA: entry of this map, null only without memory; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = table.findOrAdd(key, value, isNew);
    if ( entryRef == NULL || isNew ) {
        return NULL;
    }
    if ( vsdkIsNull(entryRef->getValue()) ) {
        entryRef->setValue(value);
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
V *
LinkedHashMap<K, V>::computeIfAbsent(const K &key, Function<K, V> &mappingFunction) {
    /// ARENA: entry of this map, or null; valid in this function.
    _LinkedHashMapEntry<K, V> *entryRef = table.find(key);
    if ( entryRef != NULL && !vsdkIsNull(entryRef->getValue()) ) {
        return &entryRef->getValue();
    }
    const long modificationCount = table.getModificationCount();
    const V value = mappingFunction.apply(key);
    if ( table.getModificationCount() != modificationCount ) {
        throw ConcurrentModificationException();
    }
    if ( vsdkIsNull(value) ) {
        return NULL;
    }
    if ( entryRef != NULL ) {
        entryRef->setValue(value);
        return &entryRef->getValue();
    }
    BOOLEAN isNew = FALSE;
    entryRef = table.findOrAdd(key, value, isNew);
    if ( entryRef == NULL ) {
        return NULL;
    }
    return &entryRef->getValue();
}

template <class K, class V>
void
LinkedHashMap<K, V>::putAll(const LinkedHashMap<K, V> &other) {
    /// ARENA: entry of the other map, which owns it; valid in this function.
    const _LinkedHashMapEntry<K, V> *entryRef = other.table.getFirst();
    while ( entryRef != NULL ) {
        put(entryRef->getKey(), entryRef->getValue());
        entryRef = entryRef->getAfter();
    }
}

template <class K, class V>
BOOLEAN
LinkedHashMap<K, V>::equals(const LinkedHashMap<K, V> &other) const {
    if ( size() != other.size() ) {
        return FALSE;
    }
    /// ARENA: entry of this map; valid in this function.
    const _LinkedHashMapEntry<K, V> *entryRef = table.getFirst();
    while ( entryRef != NULL ) {
        /// ARENA: entry of the other map, or null; valid in this loop.
        const _LinkedHashMapEntry<K, V> *otherRef = other.table.find(entryRef->getKey());
        if ( otherRef == NULL || !Objects<V>::equals(entryRef->getValue(), otherRef->getValue()) ) {
            return FALSE;
        }
        entryRef = entryRef->getAfter();
    }
    return TRUE;
}

template <class K, class V>
long
LinkedHashMap<K, V>::hashCode() const {
    unsigned long hash = 0;
    /// ARENA: entry of this map; valid in this function.
    const _LinkedHashMapEntry<K, V> *entryRef = table.getFirst();
    while ( entryRef != NULL ) {
        hash = (hash + (unsigned long)entryRef->hashCode()) & 0xFFFFFFFFUL;
        entryRef = entryRef->getAfter();
    }
    return vsdkJavaInt(hash);
}
