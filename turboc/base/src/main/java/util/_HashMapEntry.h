#ifndef __HASH_MAP_ENTRY__
#define __HASH_MAP_ENTRY__

#include "java/util/_HashMapNode.h"

/**
An entry of a `HashMap` bucket (internal to `HashMap`).
*/
template <class K, class V>
class _HashMapEntry : public _HashMapNode {
  private:
    K key;
    V value;

  public:
    _HashMapEntry(long inHash, const K &inKey, const V &inValue):
        _HashMapNode(inHash),
        key(inKey),
        value(inValue)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
};


#endif
