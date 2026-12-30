#ifndef __JAVA_TREE_MAP_ENTRY__
#define __JAVA_TREE_MAP_ENTRY__

#include "java/util/_TreeMapNode.h"

namespace java {

/**
An entry of a `TreeMap` (internal to `TreeMap`).
*/
template <class K, class V>
class _TreeMapEntry : public _TreeMapNode {
  private:
    K key;
    V value;

  public:
    _TreeMapEntry(const K &inKey, const V &inValue) :
        key(inKey),
        value(inValue)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
};

}

#endif
