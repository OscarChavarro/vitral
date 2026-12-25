#include "java/util/HashMap.h"
namespace java {

template <class K, class V>
inline size_t
HashMap<K, V>::hashFNV1a(const unsigned char *bytesRef, size_t length) {
    const size_t offset = static_cast<size_t>(1469598103934665603ULL);
    const size_t prime = static_cast<size_t>(1099511628211ULL);
    size_t hash = offset;
    for ( size_t i = 0; i < length; i++ ) {
        hash ^= static_cast<size_t>(bytesRef[i]);
        hash *= prime;
    }
    return hash;
}

template <class K, class V>
template <class T>
inline size_t
HashMap<K, V>::hashKeyValue(const T &value) {
    return HashMap<K, V>::hashFNV1a(reinterpret_cast<const unsigned char *>(&value), sizeof(T));
}

template <class K, class V>
template <class T>
inline size_t
HashMap<K, V>::hashKeyValue(T *const &valueRef) {
    return reinterpret_cast<size_t>(valueRef);
}

template <class K, class V>
template <class T>
inline size_t
HashMap<K, V>::hashKeyValue(const T *const &valueRef) {
    return reinterpret_cast<size_t>(valueRef);
}

template <class K, class V>
inline size_t
HashMap<K, V>::hashKeyValue(const java::String &value) {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *textRef = value.c_str();
    return hashFNV1a(
        reinterpret_cast<const unsigned char *>(textRef),
        std::strlen(textRef));
}

template <class K, class V>
HashMap<K, V>::HashMap():
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    maxLoadFactor(0.75F)
{
    initialize(16);
}

template <class K, class V>
HashMap<K, V>::HashMap(long initialCapacity):
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    maxLoadFactor(0.75F)
{
    initialize(initialCapacity <= 0 ? 16 : initialCapacity);
}

template <class K, class V>
HashMap<K, V>::HashMap(const HashMap &other):
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    maxLoadFactor(other.maxLoadFactor)
{
    initialize(other.bucketCount <= 0 ? 16 : other.bucketCount);
    for ( long i = 0; i < other.bucketCount; i++ ) {
        /// ARENA: entry of a bucket of the other map, which owns it; valid in this loop.
        Entry *currentRef = other.buckets[i];
        while ( currentRef != nullptr ) {
            put(currentRef->getKey(), currentRef->getValue());
            currentRef = currentRef->getNext();
        }
    }
}

template <class K, class V>
HashMap<K, V>::~HashMap() {
    clear();
}

template <class K, class V>
HashMap<K, V> &
HashMap<K, V>::operator=(const HashMap &other) {
    if ( this == &other ) {
        return *this;
    }
    clear();
    maxLoadFactor = other.maxLoadFactor;
    initialize(other.bucketCount <= 0 ? 16 : other.bucketCount);
    for ( long i = 0; i < other.bucketCount; i++ ) {
        /// ARENA: entry of a bucket of the other map, which owns it; valid in this loop.
        Entry *currentRef = other.buckets[i];
        while ( currentRef != nullptr ) {
            put(currentRef->getKey(), currentRef->getValue());
            currentRef = currentRef->getNext();
        }
    }
    return *this;
}

template <class K, class V>
void
HashMap<K, V>::initialize(long initialBucketCount) {
    if ( initialBucketCount <= 0 ) {
        initialBucketCount = 16;
    }

    buckets = new Entry *[initialBucketCount];
    if ( buckets == nullptr ) {
        bucketCount = 0;
        return;
    }

    bucketCount = initialBucketCount;
    for ( long i = 0; i < bucketCount; i++ ) {
        buckets[i] = nullptr;
    }
}

template <class K, class V>
void
HashMap<K, V>::clear() {
    if ( buckets != nullptr ) {
        for ( long i = 0; i < bucketCount; i++ ) {
            /// OWN: entry of a bucket of this map; deleted in this loop.
            Entry *current = buckets[i];
            while ( current != nullptr ) {
                /// OWN: next entry of the bucket; deleted in the next turn of the loop.
                Entry *next = current->getNext();
                delete current;
                current = next;
            }
            buckets[i] = nullptr;
        }
        delete[] buckets;
        buckets = nullptr;
    }

    bucketCount = 0;
    elementCount = 0;
}

template <class K, class V>
long
HashMap<K, V>::size() const {
    return elementCount;
}

template <class K, class V>
bool
HashMap<K, V>::isEmpty() const {
    return elementCount == 0;
}

template <class K, class V>
long
HashMap<K, V>::bucketIndexFor(const K &key) const {
    if ( bucketCount <= 0 ) {
        return 0;
    }
    const size_t hashValue = hashKeyValue(key);
    return static_cast<long>(hashValue % static_cast<size_t>(bucketCount));
}

template <class K, class V>
bool
HashMap<K, V>::containsKey(const K &key) const {
    return tryGet(key, nullptr);
}

template <class K, class V>
V *
HashMap<K, V>::get(const K &key) {
    if ( buckets == nullptr || bucketCount <= 0 ) {
        return nullptr;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != nullptr ) {
        if ( Objects::equals(currentRef->getKey(), key) ) {
            return &currentRef->getValue();
        }
        currentRef = currentRef->getNext();
    }

    return nullptr;
}

template <class K, class V>
const V *
HashMap<K, V>::get(const K &key) const {
    if ( buckets == nullptr || bucketCount <= 0 ) {
        return nullptr;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != nullptr ) {
        if ( Objects::equals(currentRef->getKey(), key) ) {
            return &currentRef->getValue();
        }
        currentRef = currentRef->getNext();
    }

    return nullptr;
}

template <class K, class V>
bool
HashMap<K, V>::tryGet(const K &key, V *valueOutRef) const {
    if ( buckets == nullptr || bucketCount <= 0 ) {
        return false;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != nullptr ) {
        if ( Objects::equals(currentRef->getKey(), key) ) {
            if ( valueOutRef != nullptr ) {
                *valueOutRef = currentRef->getValue();
            }
            return true;
        }
        currentRef = currentRef->getNext();
    }

    return false;
}

template <class K, class V>
V
HashMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const {
    V value = defaultValue;
    if ( tryGet(key, &value) ) {
        return value;
    }
    return defaultValue;
}

template <class K, class V>
void
HashMap<K, V>::rehash(long newBucketCount) {
    if ( newBucketCount <= bucketCount || buckets == nullptr ) {
        return;
    }

    /// OWN: handed to `buckets`.
    Entry **newBuckets = new Entry *[newBucketCount];
    if ( newBuckets == nullptr ) {
        return;
    }
    for ( long i = 0; i < newBucketCount; i++ ) {
        newBuckets[i] = nullptr;
    }

    for ( long i = 0; i < bucketCount; i++ ) {
        /// BORROW: `nextRef`, element of `buckets`; valid in this function; never deleted here.
        Entry *currentRef = buckets[i];
        while ( currentRef != nullptr ) {
            /// ARENA: next entry of the old bucket, moved in the next turn; still owned by this
            /// map.
            Entry *nextRef = currentRef->getNext();
            const size_t hashValue = hashKeyValue(currentRef->getKey());
            const long newIndex = static_cast<long>(hashValue % static_cast<size_t>(newBucketCount));
            currentRef->setNext(newBuckets[newIndex]);
            newBuckets[newIndex] = currentRef;
            currentRef = nextRef;
        }
    }

    delete[] buckets;
    buckets = newBuckets;
    bucketCount = newBucketCount;
}

template <class K, class V>
bool
HashMap<K, V>::put(const K &key, const V &value) {
    if ( buckets == nullptr || bucketCount <= 0 ) {
        initialize(16);
        if ( buckets == nullptr ) {
            return false;
        }
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != nullptr ) {
        if ( Objects::equals(currentRef->getKey(), key) ) {
            currentRef->setValue(value);
            return true;
        }
        currentRef = currentRef->getNext();
    }

    /// OWN: handed to its bucket in `buckets`; deleted in `HashMap::clear` or `HashMap::remove`.
    Entry *entry = new Entry(key, value, buckets[index]);
    if ( entry == nullptr ) {
        return false;
    }
    buckets[index] = entry;
    elementCount++;

    const float maxElements = static_cast<float>(bucketCount) * maxLoadFactor;
    if ( static_cast<float>(elementCount) > maxElements ) {
        rehash(bucketCount * 2);
    }
    return true;
}

template <class K, class V>
bool
HashMap<K, V>::remove(const K &key) {
    if ( buckets == nullptr || bucketCount <= 0 ) {
        return false;
    }

    const long index = bucketIndexFor(key);
    /// OWN: entry of a bucket of this map; deleted in this function when it has the key.
    Entry *current = buckets[index];
    /// BORROW: `current`; valid in this function; never deleted here.
    Entry *previousRef = nullptr;
    while ( current != nullptr ) {
        if ( Objects::equals(current->getKey(), key) ) {
            if ( previousRef == nullptr ) {
                buckets[index] = current->getNext();
            } else {
                previousRef->setNext(current->getNext());
            }
            delete current;
            elementCount--;
            return true;
        }
        previousRef = current;
        current = current->getNext();
    }

    return false;
}

}
