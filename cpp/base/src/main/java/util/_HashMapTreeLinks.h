#ifndef __HASH_MAP_TREE_LINKS__
#define __HASH_MAP_TREE_LINKS__

namespace java {

template <class K, class V>
class _HashMapEntry;

/**
Place of an entry of a `HashMap` in the red-black tree of its bucket
(internal to `HashMap`). It is apart from the entry, as most of the buckets
are plain lists, and because an entry must not move when its bucket turns
into a tree: `HashMap::get` gives a pointer to its value.
*/
template <class K, class V>
class _HashMapTreeLinks {
  private:
    /// ARENA: entries of the same bucket of the `HashMap`, or null; deleted by it.
    _HashMapEntry<K, V> *parentRef;
    /// ARENA: as `parentRef`.
    _HashMapEntry<K, V> *leftRef;
    /// ARENA: as `parentRef`.
    _HashMapEntry<K, V> *rightRef;
    /// ARENA: as `parentRef`; the entry whose next one is this entry.
    _HashMapEntry<K, V> *previousRef;
    bool red;

  public:
    _HashMapTreeLinks():
        parentRef(nullptr),
        leftRef(nullptr),
        rightRef(nullptr),
        previousRef(nullptr),
        red(false)
    {
    }

    /// ARENA (return): entry of the same bucket, or null.
    _HashMapEntry<K, V> *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void setParent(_HashMapEntry<K, V> *valueRef) { parentRef = valueRef; }
    /// ARENA (return): entry of the same bucket, or null.
    _HashMapEntry<K, V> *getChild(bool isLeft) const { return isLeft ? leftRef : rightRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void
    setChild(bool isLeft, _HashMapEntry<K, V> *valueRef)
    {
        if ( isLeft ) {
            leftRef = valueRef;
        }
        else {
            rightRef = valueRef;
        }
    }
    /// ARENA (return): entry of the same bucket, or null.
    _HashMapEntry<K, V> *getPrevious() const { return previousRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void setPrevious(_HashMapEntry<K, V> *valueRef) { previousRef = valueRef; }
    bool isRed() const { return red; }
    void setRed(bool value) { red = value; }
};

}

#endif
