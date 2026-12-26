#ifndef __JAVA_LINKED_HASH_MAP__
#define __JAVA_LINKED_HASH_MAP__

#include "java/util/Optional.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/Map.h"
#include "java/util/Objects.h"
#include "java/util/_LinkedHashTable.h"
#include "java/util/_LinkedHashView.h"

namespace java {

/**
Emulation of `java.util.LinkedHashMap`: a hash table whose entries are given
in the order in which their keys were first inserted; putting a key that is
present does not change its place. The class of a key must have `equals` and
`hashCode`, as in `HashMap`.

C++ port notes: `get`, `putIfAbsent` and `computeIfAbsent` give a pointer to
the value, null when Java gives null. An entry does not move while its key is
in the map. `put` and `remove` give a copy of the previous value in an
`Optional`. A value that is a null pointer is the null of Java. The iterators are
objects, for `while ( iterator.hasNext() )`. The order of access of Java
(`removeEldestEntry`) is not here.
*/
template <class K, class V>
class LinkedHashMap final: public Map<K, V> {
  public:
    /** As Java `Map.Entry`: `getKey`, `getValue`, `setValue` */
    using Entry = _LinkedHashMapEntry<K, V>;

  private:
    _LinkedHashTable<K, V> table;

    template <class T>
    static bool
    isNull(const T &)
    {
        return false;
    }

    template <class T>
    static bool
    isNull(T *const &valueRef)
    {
        return valueRef == nullptr;
    }

  public:
    LinkedHashMap(): table(16) {}

    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit LinkedHashMap(long initialCapacity): table(initialCapacity) {}

    /**
    As Java, the table keeps its capacity.
    */
    void clear() override { table.clear(); }
    long size() const override { return table.size(); }
    bool isEmpty() const override { return table.size() == 0; }

    bool containsKey(const K &key) const override { return table.find(key) != nullptr; }

    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *
    get(const K &key) override
    {
        /// ARENA: entry of this map, or null; valid in this function.
        Entry *entryRef = table.find(key);
        return entryRef == nullptr ? nullptr : &entryRef->getValue();
    }

    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    const V *
    get(const K &key) const override
    {
        /// ARENA: entry of this map, or null; valid in this function.
        const Entry *entryRef = table.find(key);
        return entryRef == nullptr ? nullptr : &entryRef->getValue();
    }

    const V &
    getOrDefault(const K &key, const V &defaultValue) const
    {
        /// ARENA: entry of this map, or null; valid in this function.
        const Entry *entryRef = table.find(key);
        return entryRef == nullptr ? defaultValue : entryRef->getValue();
    }

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V>
    put(const K &key, const V &value) override
    {
        bool isNew = false;
        /// ARENA: entry of this map; valid in this function.
        Entry *entryRef = table.findOrAdd(key, value, isNew);
        if ( isNew ) {
            return Optional<V>();
        }
        Optional<V> previous = Optional<V>::ofNullable(&entryRef->getValue());
        entryRef->setValue(value);
        return previous;
    }

    /**
    Puts the value only when the key is not present, or when its value is a
    null pointer.
    @return the value that the key has and keeps, or null when the given one
    was put (Java: the previous value, or null)
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *
    putIfAbsent(const K &key, const V &value)
    {
        bool isNew = false;
        /// ARENA: entry of this map; valid in this function.
        Entry *entryRef = table.findOrAdd(key, value, isNew);
        if ( isNew ) {
            return nullptr;
        }
        if ( isNull(entryRef->getValue()) ) {
            entryRef->setValue(value);
            return nullptr;
        }
        return &entryRef->getValue();
    }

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
    template <class F>
    V *
    computeIfAbsent(const K &key, const F &mappingFunction)
    {
        /// ARENA: entry of this map, or null; valid in this function.
        Entry *entryRef = table.find(key);
        if ( entryRef != nullptr && !isNull(entryRef->getValue()) ) {
            return &entryRef->getValue();
        }
        const int modificationCount = table.getModificationCount();
        const V value = mappingFunction(key);
        if ( table.getModificationCount() != modificationCount ) {
            throw ConcurrentModificationException();
        }
        if ( isNull(value) ) {
            return nullptr;
        }
        bool isNew = true;
        if ( entryRef == nullptr ) {
            entryRef = table.findOrAdd(key, value, isNew);
        }
        else {
            entryRef->setValue(value);
        }
        return &entryRef->getValue();
    }

    void
    putAll(const LinkedHashMap &other)
    {
        /// ARENA: entry of the other map, which owns it; valid in this loop.
        for ( const Entry *entryRef = other.table.getFirst(); entryRef != nullptr;
              entryRef = entryRef->_getAfter() ) {
            put(entryRef->getKey(), entryRef->getValue());
        }
    }

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    Optional<V>
    remove(const K &key) override
    {
        /// ARENA: entry of this map, or null; valid in this function.
        Entry *entryRef = table.find(key);
        if ( entryRef == nullptr ) {
            return Optional<V>();
        }
        Optional<V> previous = Optional<V>::ofNullable(&entryRef->getValue());
        table.removeEntry(entryRef);
        return previous;
    }

    /**
    @return the entries, in the order of insertion: a view of the map, as in
    Java
    */
    _LinkedHashView<K, V, _LinkedHashEntryOf<K, V>>
    entrySet()
    {
        return _LinkedHashView<K, V, _LinkedHashEntryOf<K, V>>(table);
    }

    _LinkedHashView<K, V, _LinkedHashConstantEntryOf<K, V>>
    entrySet() const
    {
        return _LinkedHashView<K, V, _LinkedHashConstantEntryOf<K, V>>(table);
    }

    /**
    @return the keys, in the order of insertion: a view of the map, as in Java
    */
    _LinkedHashView<K, V, _LinkedHashKeyOf<K, V>>
    keySet() const
    {
        return _LinkedHashView<K, V, _LinkedHashKeyOf<K, V>>(table);
    }

    /**
    @return the values, in the order of insertion of their keys: a view of the
    map, as in Java
    */
    _LinkedHashView<K, V, _LinkedHashValueOf<K, V>>
    values() const
    {
        return _LinkedHashView<K, V, _LinkedHashValueOf<K, V>>(table);
    }

    /**
    As Java `Map.equals`: the same keys, with equal values, in any order.
    */
    bool
    equals(const LinkedHashMap &other) const
    {
        if ( size() != other.size() ) {
            return false;
        }
        /// ARENA: entry of this map; valid in this loop.
        for ( const Entry *entryRef = table.getFirst(); entryRef != nullptr;
              entryRef = entryRef->_getAfter() ) {
            /// ARENA: entry of the other map, or null; valid in this loop.
            const Entry *otherRef = other.table.find(entryRef->getKey());
            if ( otherRef == nullptr || !Objects::equals(entryRef->getValue(), otherRef->getValue()) ) {
                return false;
            }
        }
        return true;
    }

    /**
    As Java `Map.hashCode`: the sum of the ones of the entries.
    */
    int
    hashCode() const
    {
        unsigned int hash = 0;
        /// ARENA: entry of this map; valid in this loop.
        for ( const Entry *entryRef = table.getFirst(); entryRef != nullptr;
              entryRef = entryRef->_getAfter() ) {
            hash += static_cast<unsigned int>(entryRef->hashCode());
        }
        return static_cast<int>(hash);
    }
};

}

#endif
