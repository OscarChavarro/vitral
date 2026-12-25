#ifndef __HASH_MAP_ENTRY__
#define __HASH_MAP_ENTRY__

#include "java/util/_HashMapTreeLinks.h"
namespace java {

/**
An entry of a `HashMap` bucket (internal to `HashMap`).
*/
template <class K, class V>
class _HashMapEntry {
  private:
    int hash;
    K key;
    V value;
    /// ARENA: next entry of the same bucket of the `HashMap`; deleted in `HashMap::~HashMap`,
    /// `HashMap::clear` or `HashMap::remove`.
    _HashMapEntry *nextRef;
    /// OWN: place in the tree of the bucket, or null when the bucket is a plain list; deleted in
    /// `setTree` or in the destructor.
    _HashMapTreeLinks<K, V> *tree;

    _HashMapEntry(const _HashMapEntry &);
    _HashMapEntry &operator=(const _HashMapEntry &);

  public:

    _HashMapEntry(int inHash, const K &inKey, const V &inValue):
        hash(inHash),
        key(inKey),
        value(inValue),
        nextRef(nullptr),
        tree(nullptr)
    {
    }

    ~_HashMapEntry() { delete tree; }

    int getHash() const { return hash; }
    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
    /// ARENA (return): entry of the same bucket of the `HashMap`, or null.
    _HashMapEntry *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: entry of the same bucket of the `HashMap`, or null.
    void setNext(_HashMapEntry *valueRef) { nextRef = valueRef; }
    /// BORROW (return): links owned by this entry, or null; valid until `setTree`.
    _HashMapTreeLinks<K, V> *getTree() const { return tree; }
    /// OWN: `inTree`: ownership passes to this entry, or null.
    void
    setTree(_HashMapTreeLinks<K, V> *inTree)
    {
        if ( inTree != tree ) {
            delete tree;
            tree = inTree;
        }
    }
};

}

#endif
