#ifndef __HASH_MAP__
#define __HASH_MAP__

#include <cstddef>
#include <cstring>

#include "java/lang/Object.h"
#include "java/lang/String.h"
#include "java/util/Objects.h"
#include "java/util/_HashMapEntry.h"
namespace java {
template <class K, class V>
class HashMap final: public Object {
  private:
    using Entry = _HashMapEntry<K, V>;

    /// OWN: array of buckets deleted in `clear` and `rehash`; its entries deleted in `clear` and
    /// `remove`.
    Entry **buckets;
    long bucketCount;
    long elementCount;
    float maxLoadFactor;

    void initialize(long initialBucketCount);
    void rehash(long newBucketCount);
    long bucketIndexFor(const K &key) const;
    /**
    @return true if the key is present, giving its value through `valueOutRef`
    when it is not nullptr
    */
    /// BORROW: `valueOutRef`: valid during the call; never deleted here.
    bool tryGet(const K &key, V *valueOutRef) const;

    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    static size_t hashFNV1a(const unsigned char *bytesRef, size_t length);

    template <class T>
    static size_t hashKeyValue(const T &value);

    static size_t hashKeyValue(const java::String &value);

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    template <class T>
    static size_t hashKeyValue(T *const &valueRef);

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    template <class T>
    static size_t hashKeyValue(const T *const &valueRef);

  public:
    HashMap();
    explicit HashMap(long initialCapacity);
    HashMap(const HashMap &other);
    ~HashMap() final;

    HashMap &operator=(const HashMap &other);

    void clear();
    long size() const;
    bool isEmpty() const;

    bool containsKey(const K &key) const;
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    V *get(const K &key);
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed
    /// or the map is cleared or assigned.
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;
    bool put(const K &key, const V &value);
    bool remove(const K &key);
};
}

#include "java/util/HashMap.txx"

#endif
