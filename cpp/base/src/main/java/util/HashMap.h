#ifndef __HASH_MAP__
#define __HASH_MAP__

#include <cstddef>

#include "java/lang/Object.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/Objects.h"
#include "java/util/_HashMapEntry.h"
namespace java {

/**
Emulation of `java.util.HashMap` that follows the table of JDK 17: buckets
chosen by `Objects::hashCode` of the key (the class of a key must have
`equals` and `hashCode`), a power of two of them, doubled when the map is
filled over its load factor, and buckets with many entries turned into
red-black trees. So `keySet` and `values` give the order of a Java program
when the hash of the keys does not come from their address.

C++ port notes: `get` gives a pointer to the value, null when the key is
absent. An entry does not move while its key is in the map. `put` and
`remove` do not give the previous value, which would be a copy.
*/
template <class K, class V>
class HashMap final: public Object {
  private:
    using Entry = _HashMapEntry<K, V>;
    using Links = _HashMapTreeLinks<K, V>;

    static const long DEFAULT_INITIAL_CAPACITY = 16;
    static const long MAXIMUM_CAPACITY = 1L << 30;
    // Entries of a bucket that turn it into a tree, and back into a list
    static const long TREEIFY_THRESHOLD = 8;
    static const long UNTREEIFY_THRESHOLD = 6;
    // A smaller table is doubled instead of getting a tree
    static const long MIN_TREEIFY_CAPACITY = 64;

    /// OWN: array of buckets, null until the first `put`; deleted in the destructor and `resize`.
    /// Its entries are deleted in `clear` and `remove`.
    Entry **buckets;
    long bucketCount;
    long elementCount;
    // Size that doubles the table; the first capacity while there is no table
    long threshold;
    float loadFactor;

    static int spreadHash(const K &key);
    static long tableSizeFor(long capacity);

    /// BORROW (return): entry of this map with the key, or null; valid until its key is removed.
    Entry *findEntry(const K &key) const;
    void putAll(const HashMap &other);
    void resize();
    void splitTree(Entry **newBucketsRef, long index);

    template <class T>
    static auto compareKeys(const T &a, const T &b, int) -> decltype(static_cast<int>(a.compareTo(b)));
    template <class T>
    static auto compareKeys(const T &a, const T &b, long) -> decltype(static_cast<int>(a % b));
    static int compareKeys(const float &a, const float &b, long);
    static int compareKeys(const double &a, const double &b, long);
    template <class T>
    static int compareKeys(const T &a, const T &b, ...);

    // Trees. All the entries of these parameters are ARENA: owned by the
    // table of this map
    static Links *links(const Entry *entryRef) { return entryRef->getTree(); }
    static bool isRed(const Entry *entryRef) { return entryRef != nullptr && links(entryRef)->isRed(); }
    static Entry *rootOf(Entry *entryRef);
    static bool goesLeft(int hash, const K &key, const Entry *newRef, const Entry *entryRef);
    static Entry *findInTree(Entry *rootRef, int hash, const K &key);
    static void replaceChild(Entry *&rootRef, Entry *parentRef, Entry *oldRef, Entry *newRef);
    static void rotate(Entry *&rootRef, Entry *entryRef, bool isLeft);
    static Entry *balanceInsertion(Entry *rootRef, Entry *entryRef);
    static Entry *balanceDeletion(Entry *rootRef, Entry *entryRef);
    static void moveRootToFront(Entry *&bucketRef, Entry *rootRef);
    static void treeify(Entry *&bucketRef);
    static void untreeify(Entry *firstRef);
    static void putInTree(Entry *&bucketRef, Entry *newRef);
    static void removeFromTree(Entry *&bucketRef, Entry *entryRef);

  public:
    HashMap();
    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit HashMap(long initialCapacity);
    HashMap(const HashMap &other);
    ~HashMap() final;

    HashMap &operator=(const HashMap &other);

    /**
    As Java, the table keeps its capacity.
    */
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
    /**
    @return true
    */
    bool put(const K &key, const V &value);
    /**
    @return true if the key was present
    */
    bool remove(const K &key);

    /**
    @return copy of the keys, in the iteration order of Java's `keySet`
    */
    ArrayList<K> keySet() const;
    /**
    @return copy of the values, in the iteration order of Java's `values`
    */
    ArrayList<V> values() const;
};
}

#include "java/util/HashMap.txx"

#endif
