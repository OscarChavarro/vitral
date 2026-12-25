#ifndef __JAVA_LINKED_HASH_TABLE__
#define __JAVA_LINKED_HASH_TABLE__

#include <cstddef>
#include <new>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/Objects.h"
#include "java/util/_LinkedHashMapEntry.h"

namespace java {

/**
The table of `LinkedHashMap` and `LinkedHashSet` (internal to them): buckets
as in Java `HashMap` (a power of two of them, doubled when the map is filled
over its load factor, 0.75), and the entries linked in the order of
insertion, which is the one of their iteration. So the order inside of a
bucket is not seen, and a new entry goes at its start.

The entries are made in blocks of growing size, and the places of the removed
ones are used again: the maps are often many and small, or are cleared and
filled again. A table that never had keys has no memory. Deviation: a bucket
with many entries is not turned into a tree.
*/
template <class K, class V>
class _LinkedHashTable {
  private:
    using Entry = _LinkedHashMapEntry<K, V>;

    // Header of the memory for some entries
    class Block {
      private:
        /// OWN: block made before this one, or null; released by the table.
        Block *previous;

      public:
        /// OWN: `inPrevious`: ownership passes to this block, or null.
        explicit Block(Block *inPrevious): previous(inPrevious) {}
        /// OWN (return): block made before this one, or null.
        Block *getPrevious() const { return previous; }
    };

    static const long MINIMUM_BUCKETS = 16;
    static const long MAXIMUM_CAPACITY = 1L << 30;
    static const long SMALLEST_BLOCK = 4;
    static const long LARGEST_BLOCK = 256;

    /// OWN: array of buckets, null until the first key; deleted in the destructor and `rehash`.
    /// Its entries are destroyed in `clear` and `remove`.
    Entry **buckets;
    long bucketCount;
    long elementCount;
    // As Java `HashMap.modCount`: with it, an iterator sees that the table changed
    int modificationCount;
    /// ARENA: first entry in the order of insertion, or null.
    Entry *firstRef;
    /// ARENA: last entry in the order of insertion, or null.
    Entry *lastRef;
    /// OWN: memory of the entries, in a chain; released in the destructor.
    Block *blocks;
    /// ARENA: place of a removed entry, in a chain; part of `blocks`.
    void *releasedRef;
    /// ARENA: places of the last block that were never used; part of `blocks`.
    char *unusedRef;
    long unusedCount;

    /// ARENA (return): bucket of the hash; valid until `rehash`.
    Entry *&bucketOf(int hash) const { return buckets[static_cast<long>(hash) & (bucketCount - 1)]; }

    static int
    spreadHash(const K &key)
    {
        const unsigned int hash = static_cast<unsigned int>(Objects::hashCode(key));
        return static_cast<int>(hash ^ (hash >> 16));
    }

    static long
    tableSizeFor(long capacity)
    {
        if ( capacity < 0 ) {
            throw IllegalArgumentException(
                String("Illegal initial capacity: ") + String::valueOf(capacity));
        }
        long size = 1;
        while ( size < capacity && size < MAXIMUM_CAPACITY ) {
            size *= 2;
        }
        return size;
    }

    /// OWN (return): array of `count` null buckets; the caller deletes it.
    static Entry **
    newBuckets(long count)
    {
        /// OWN: handed to the caller.
        Entry **array = new Entry *[count];
        for ( long i = 0; i < count; i++ ) {
            array[i] = nullptr;
        }
        return array;
    }

    /// ARENA (return): entry of this table with the key, or null.
    Entry *
    findWithHash(const K &key, int hash) const
    {
        /// ARENA: entry of a bucket of this table; valid in this function.
        Entry *currentRef = bucketOf(hash);
        while ( currentRef != nullptr ) {
            if ( currentRef->_getHash() == hash && Objects::equals(currentRef->getKey(), key) ) {
                return currentRef;
            }
            currentRef = currentRef->_getNext();
        }
        return nullptr;
    }

    void
    rehash()
    {
        delete[] buckets;
        buckets = nullptr;
        bucketCount *= 2;
        buckets = newBuckets(bucketCount);
        /// ARENA: entry of this table; valid in this loop.
        for ( Entry *currentRef = firstRef; currentRef != nullptr; currentRef = currentRef->_getAfter() ) {
            /// ARENA: bucket of the entry; valid in this loop.
            Entry *&bucketRef = bucketOf(currentRef->_getHash());
            currentRef->_setNext(bucketRef);
            bucketRef = currentRef;
        }
    }

    /// ARENA (return): place for an entry; part of `blocks`.
    void *
    takePlace()
    {
        if ( releasedRef != nullptr ) {
            /// ARENA: place of a removed entry; handed to the caller.
            void *placeRef = releasedRef;
            releasedRef = *static_cast<void **>(placeRef);
            return placeRef;
        }
        if ( unusedCount == 0 ) {
            long entries = elementCount < SMALLEST_BLOCK ? SMALLEST_BLOCK : elementCount;
            if ( entries > LARGEST_BLOCK ) {
                entries = LARGEST_BLOCK;
            }
            const std::size_t header =
                (sizeof(Block) + alignof(Entry) - 1) / alignof(Entry) * alignof(Entry);
            /// OWN: handed to `blocks`.
            char *memory = static_cast<char *>(
                ::operator new(header + sizeof(Entry) * static_cast<std::size_t>(entries)));
            blocks = new (memory) Block(blocks);
            unusedRef = memory + header;
            unusedCount = entries;
        }
        /// ARENA: place never used; handed to the caller.
        void *placeRef = unusedRef;
        unusedRef += sizeof(Entry);
        unusedCount--;
        return placeRef;
    }

    /**
    Destroys an entry and keeps its place for a new one.
    */
    /// ARENA: `entryRef`: entry already out of the bucket and of the order.
    void
    destroy(Entry *entryRef)
    {
        entryRef->~Entry();
        /// ARENA: place of the entry; handed to `releasedRef`.
        void *placeRef = entryRef;
        *static_cast<void **>(placeRef) = releasedRef;
        releasedRef = placeRef;
    }

    template <class T>
    static void
    swap(T &a, T &b)
    {
        T previous = a;
        a = b;
        b = previous;
    }

    void
    exchange(_LinkedHashTable &other)
    {
        swap(buckets, other.buckets);
        swap(bucketCount, other.bucketCount);
        swap(elementCount, other.elementCount);
        swap(firstRef, other.firstRef);
        swap(lastRef, other.lastRef);
        swap(blocks, other.blocks);
        swap(releasedRef, other.releasedRef);
        swap(unusedRef, other.unusedRef);
        swap(unusedCount, other.unusedCount);
        modificationCount++;
        other.modificationCount++;
    }

    void
    addAll(const _LinkedHashTable &other)
    {
        bool isNew = false;
        /// ARENA: entry of the other table, which owns it; valid in this loop.
        for ( const Entry *currentRef = other.firstRef; currentRef != nullptr;
              currentRef = currentRef->_getAfter() ) {
            findOrAdd(currentRef->getKey(), currentRef->getValue(), isNew);
        }
    }

  public:
    /**
    @throws IllegalArgumentException when `initialCapacity` is negative
    */
    explicit _LinkedHashTable(long initialCapacity):
        buckets(nullptr),
        bucketCount(tableSizeFor(initialCapacity)),
        elementCount(0),
        modificationCount(0),
        firstRef(nullptr),
        lastRef(nullptr),
        blocks(nullptr),
        releasedRef(nullptr),
        unusedRef(nullptr),
        unusedCount(0)
    {
    }

    _LinkedHashTable(const _LinkedHashTable &other): _LinkedHashTable(other.bucketCount)
    {
        addAll(other);
    }

    _LinkedHashTable(_LinkedHashTable &&other): _LinkedHashTable(MINIMUM_BUCKETS)
    {
        exchange(other);
    }

    ~_LinkedHashTable()
    {
        clear();
        delete[] buckets;
        while ( blocks != nullptr ) {
            /// OWN: next block to release; handed to `blocks`.
            Block *previous = blocks->getPrevious();
            ::operator delete(static_cast<void *>(blocks));
            blocks = previous;
        }
    }

    _LinkedHashTable &
    operator=(const _LinkedHashTable &other)
    {
        if ( this != &other ) {
            clear();
            addAll(other);
        }
        return *this;
    }

    _LinkedHashTable &
    operator=(_LinkedHashTable &&other)
    {
        exchange(other);
        return *this;
    }

    long size() const { return elementCount; }
    int getModificationCount() const { return modificationCount; }
    /// ARENA (return): first entry in the order of insertion, or null; valid until it is removed.
    Entry *getFirst() const { return firstRef; }

    /// ARENA (return): entry with the key, or null; valid until it is removed.
    Entry *
    find(const K &key) const
    {
        return elementCount == 0 ? nullptr : findWithHash(key, spreadHash(key));
    }

    /**
    @param isNew receives true when the key was not in the table, and then it
    is added with the value
    @return the entry of the key
    */
    /// ARENA (return): entry of this table; valid until it is removed.
    Entry *
    findOrAdd(const K &key, const V &value, bool &isNew)
    {
        const int hash = spreadHash(key);
        isNew = false;
        if ( elementCount != 0 ) {
            /// ARENA: entry with the key, or null; valid in this function.
            Entry *foundRef = findWithHash(key, hash);
            if ( foundRef != nullptr ) {
                return foundRef;
            }
        }
        if ( buckets == nullptr ) {
            buckets = newBuckets(bucketCount);
        }
        /// ARENA: new entry in a place of `blocks`; destroyed in `remove` or `clear`.
        Entry *entryRef = new (takePlace()) Entry(key, value, hash);
        entryRef->_setBefore(lastRef);
        if ( lastRef == nullptr ) {
            firstRef = entryRef;
        }
        else {
            lastRef->_setAfter(entryRef);
        }
        lastRef = entryRef;
        /// ARENA: bucket of the entry; valid until `rehash`.
        Entry *&bucketRef = bucketOf(hash);
        entryRef->_setNext(bucketRef);
        bucketRef = entryRef;
        elementCount++;
        modificationCount++;
        if ( elementCount > bucketCount - bucketCount / 4 && bucketCount < MAXIMUM_CAPACITY ) {
            rehash();
        }
        isNew = true;
        return entryRef;
    }

    /**
    @return true if the key was present
    */
    bool
    remove(const K &key)
    {
        /// ARENA: entry with the key, or null; valid in this function.
        Entry *entryRef = find(key);
        if ( entryRef == nullptr ) {
            return false;
        }
        removeEntry(entryRef);
        return true;
    }

    /// ARENA: `entryRef`: entry of this table, destroyed here.
    void
    removeEntry(Entry *entryRef)
    {
        /// ARENA: bucket of the entry; valid in this function.
        Entry *&bucketRef = bucketOf(entryRef->_getHash());
        if ( bucketRef == entryRef ) {
            bucketRef = entryRef->_getNext();
        }
        else {
            /// ARENA: entry before the removed one in its bucket; valid in this function.
            Entry *previousRef = bucketRef;
            while ( previousRef->_getNext() != entryRef ) {
                previousRef = previousRef->_getNext();
            }
            previousRef->_setNext(entryRef->_getNext());
        }
        /// ARENA: neighbor in the order of insertion, or null; valid in this function.
        Entry *beforeRef = entryRef->_getBefore();
        /// ARENA: neighbor in the order of insertion, or null; valid in this function.
        Entry *afterRef = entryRef->_getAfter();
        if ( beforeRef == nullptr ) {
            firstRef = afterRef;
        }
        else {
            beforeRef->_setAfter(afterRef);
        }
        if ( afterRef == nullptr ) {
            lastRef = beforeRef;
        }
        else {
            afterRef->_setBefore(beforeRef);
        }
        elementCount--;
        modificationCount++;
        destroy(entryRef);
    }

    /**
    As Java, the table keeps its capacity.
    */
    void
    clear()
    {
        modificationCount++;
        if ( elementCount == 0 ) {
            return;
        }
        /// ARENA: entry of this table; destroyed in this loop.
        Entry *currentRef = firstRef;
        while ( currentRef != nullptr ) {
            /// ARENA: next entry; destroyed in the next turn of the loop.
            Entry *afterRef = currentRef->_getAfter();
            destroy(currentRef);
            currentRef = afterRef;
        }
        for ( long i = 0; i < bucketCount; i++ ) {
            buckets[i] = nullptr;
        }
        firstRef = nullptr;
        lastRef = nullptr;
        elementCount = 0;
    }
};

}

#endif
