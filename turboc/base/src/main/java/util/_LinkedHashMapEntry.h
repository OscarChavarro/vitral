#ifndef __LINKED_HASH_MAP_ENTRY__
#define __LINKED_HASH_MAP_ENTRY__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Objects.h"
#include "java/util/_HashMapEntry.h"

/**
An entry of a `LinkedHashMap`, as Java `Map.Entry` (internal: given by
`LinkedHashMap.entrySet()`): the one of `HashMap`, also linked in the order of
insertion. It does not move while its key is in the map.

C++ port note: `setValue` does not give the previous value, which would be a
copy.
*/
template <class K, class V>
class _LinkedHashMapEntry : public _HashMapEntry<K, V> {
  private:
    /// ARENA: previous entry in the order of insertion, or null; deleted by the map.
    _LinkedHashMapEntry<K, V> *beforeRef;
    /// ARENA: next entry in the order of insertion, or null; deleted by the map.
    _LinkedHashMapEntry<K, V> *afterRef;

  public:
    _LinkedHashMapEntry(long inHash, const K &inKey, const V &inValue):
        _HashMapEntry<K, V>(inHash, inKey, inValue),
        beforeRef(NULL),
        afterRef(NULL)
    {
    }

    BOOLEAN equals(const _LinkedHashMapEntry<K, V> &other) const
    {
        return Objects<K>::equals(this->getKey(), other.getKey()) &&
            Objects<V>::equals(this->getValue(), other.getValue());
    }

    /**
    @return a number of 32 bits (see `Objects`)
    */
    long hashCode() const
    {
        const unsigned long keyHash = (unsigned long)Objects<K>::hashCode(this->getKey());
        const unsigned long valueHash = (unsigned long)Objects<V>::hashCode(this->getValue());
        return vsdkJavaInt(keyHash ^ valueHash);
    }

    // Of the map: not part of Java `Map.Entry`

    /// ARENA (return): previous entry in the order of insertion, or null.
    _LinkedHashMapEntry<K, V> *getBefore() const { return beforeRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void setBefore(_LinkedHashMapEntry<K, V> *valueRef) { beforeRef = valueRef; }
    /// ARENA (return): next entry in the order of insertion, or null.
    _LinkedHashMapEntry<K, V> *getAfter() const { return afterRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void setAfter(_LinkedHashMapEntry<K, V> *valueRef) { afterRef = valueRef; }
};

#endif
