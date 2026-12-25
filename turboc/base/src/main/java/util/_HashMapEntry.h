#ifndef __HASH_MAP_ENTRY__
#define __HASH_MAP_ENTRY__

/**
An entry of a `HashMap` bucket (internal to `HashMap`).
*/
template <class K, class V>
class _HashMapEntry {
  private:
    K key;
    V value;
    _HashMapEntry *next;

  public:
    _HashMapEntry(const K &inKey, const V &inValue, _HashMapEntry *inNext):
        key(inKey),
        value(inValue),
        next(inNext)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
    _HashMapEntry *getNext() const { return next; }
    void setNext(_HashMapEntry *value) { next = value; }
};


#endif
