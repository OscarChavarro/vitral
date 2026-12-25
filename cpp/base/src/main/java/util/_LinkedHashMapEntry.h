#ifndef __JAVA_LINKED_HASH_MAP_ENTRY__
#define __JAVA_LINKED_HASH_MAP_ENTRY__

#include "java/util/Objects.h"

namespace java {

/**
An entry of a `LinkedHashMap`, as Java `Map.Entry` (internal: given by
`LinkedHashMap.entrySet()`). It does not move while its key is in the map.
*/
template <class K, class V>
class _LinkedHashMapEntry {
  private:
    K key;
    V value;
    /// ARENA: next entry of the same bucket, or null; owned by the table.
    _LinkedHashMapEntry *nextRef;
    /// ARENA: previous entry in the order of insertion, or null; owned by the table.
    _LinkedHashMapEntry *beforeRef;
    /// ARENA: next entry in the order of insertion, or null; owned by the table.
    _LinkedHashMapEntry *afterRef;
    int hash;

    _LinkedHashMapEntry(const _LinkedHashMapEntry &);
    _LinkedHashMapEntry &operator=(const _LinkedHashMapEntry &);

  public:
    _LinkedHashMapEntry(const K &inKey, const V &inValue, int inHash):
        key(inKey),
        value(inValue),
        nextRef(nullptr),
        beforeRef(nullptr),
        afterRef(nullptr),
        hash(inHash)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }

    /**
    Deviation: it does not give the previous value, which would be a copy.
    */
    void setValue(const V &value) { this->value = value; }

    bool
    equals(const _LinkedHashMapEntry &other) const
    {
        return Objects::equals(key, other.key) && Objects::equals(value, other.value);
    }

    int hashCode() const { return Objects::hashCode(key) ^ Objects::hashCode(value); }

    // Of the table: not part of Java `Map.Entry`

    int _getHash() const { return hash; }
    /// ARENA (return): entry of the same bucket, or null.
    _LinkedHashMapEntry *_getNext() const { return nextRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void _setNext(_LinkedHashMapEntry *valueRef) { nextRef = valueRef; }
    /// ARENA (return): previous entry in the order of insertion, or null.
    _LinkedHashMapEntry *_getBefore() const { return beforeRef; }
    /// ARENA: `valueRef`: entry of the same table, or null.
    void _setBefore(_LinkedHashMapEntry *valueRef) { beforeRef = valueRef; }
    /// ARENA (return): next entry in the order of insertion, or null.
    _LinkedHashMapEntry *_getAfter() const { return afterRef; }
    /// ARENA: `valueRef`: entry of the same table, or null.
    void _setAfter(_LinkedHashMapEntry *valueRef) { afterRef = valueRef; }
};

}

#endif
