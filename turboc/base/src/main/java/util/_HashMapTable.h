#ifndef __HASH_MAP_TABLE__
#define __HASH_MAP_TABLE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_HashMapNode.h"

/**
The table of buckets of a `HashMap` (internal to `HashMap`), as the one of
JDK 17: a power of two of them, doubled when the map is filled over its load
factor (0.75), and buckets with many entries turned into red-black trees.

C++ port note: in the cpp port this is part of `HashMap`. Here it is a class
apart that knows neither the keys nor the values, compiled once and not for
each type of map, as the trees are too much code for each one of them in the
memory of a DOS machine. So it does not delete the entries, which it only has
as `_HashMapNode`.
*/
class _HashMapTable {
  public:
    /**
    Order of the keys of two entries with the same hash: negative, zero (they
    have no order) or positive.
    */
    typedef int (*KeyOrder)(const _HashMapNode *aRef, const _HashMapNode *bRef);

  private:
    /// OWN: array of buckets, null until the first `prepare`; deleted in `discard` and `resize`.
    /// Its entries are ARENA: deleted by the `HashMap`.
    _HashMapNode **buckets;
    long bucketCount;
    long elementCount;
    // Changes of the entries, for the iterators
    long modificationCount;
    // Size that doubles the table; the first capacity while there is no table
    long threshold;
    KeyOrder keyOrder;

    _HashMapTable(const _HashMapTable &);
    _HashMapTable &operator=(const _HashMapTable &);

    // All the entries of these parameters are ARENA: owned by the `HashMap`
    void resize();
    void splitBucket(_HashMapNode **newBucketsRef, long index);
    BOOLEAN goesLeft(const _HashMapNode *newRef, const _HashMapNode *nodeRef) const;
    void treeify(_HashMapNode *&bucketRef);
    void putInTree(_HashMapNode *&bucketRef, _HashMapNode *newRef);

    static long tableSizeFor(long capacity);
    static BOOLEAN isRed(const _HashMapNode *nodeRef);
    static void replaceChild(_HashMapNode *&rootRef, _HashMapNode *parentRef, _HashMapNode *oldRef,
                             _HashMapNode *newRef);
    static void rotate(_HashMapNode *&rootRef, _HashMapNode *nodeRef, BOOLEAN isLeft);
    static _HashMapNode *balanceInsertion(_HashMapNode *rootRef, _HashMapNode *nodeRef);
    static _HashMapNode *balanceDeletion(_HashMapNode *rootRef, _HashMapNode *nodeRef);
    static void moveRootToFront(_HashMapNode *&bucketRef, _HashMapNode *rootRef);
    static void untreeify(_HashMapNode *firstRef);
    static void removeFromTree(_HashMapNode *&bucketRef, _HashMapNode *nodeRef, BOOLEAN isMovable);

  public:
    _HashMapTable(KeyOrder inKeyOrder);
    ~_HashMapTable();

    long getBucketCount() const { return bucketCount; }
    long getElementCount() const { return elementCount; }
    long getModificationCount() const { return modificationCount; }

    /// ARENA (return): first entry in the order of the table, or null; owned by the `HashMap`.
    const _HashMapNode *getFirst() const { return firstFrom(0); }
    /// ARENA (return): first entry from a bucket on, or null; owned by the `HashMap`.
    const _HashMapNode *firstFrom(long index) const;
    /// ARENA: `nodeRef`: entry of the table. Return: the next one in the order of the table, or null.
    const _HashMapNode *getFollowing(const _HashMapNode *nodeRef) const;

    /// ARENA (return): first entry of the bucket, or null; owned by the `HashMap`.
    _HashMapNode *getBucket(long index) const { return buckets[index]; }
    /// ARENA (return): first entry of the bucket for the hash, or null; owned by the `HashMap`.
    _HashMapNode *
    getBucketOf(long hash) const
    {
        return elementCount == 0 ? (_HashMapNode *)NULL : buckets[hash & (bucketCount - 1)];
    }

    /**
    @return the root of the tree of an entry
    */
    /// ARENA: `nodeRef`: entry of a tree of the table. Return: as it.
    static _HashMapNode *rootOf(_HashMapNode *nodeRef);

    /**
    Capacity of the first table, which is not made yet.
    @throws IllegalArgumentException when `capacity` is negative
    */
    void setInitialCapacity(long capacity);

    /**
    Capacity of the first table for the entries of another map.
    */
    void setInitialCapacityFor(long numberOfElements);

    /**
    Makes the first table when there is none.
    @return false without memory for it (Turbo C++ 3.0)
    */
    BOOLEAN prepare();

    /**
    Adds an entry whose key is not in the table (after `prepare`).
    */
    /// ARENA: `nodeRef`: entry owned by the `HashMap`; valid until `remove`, `empty` or `discard`.
    void add(_HashMapNode *nodeRef);

    /**
    Takes an entry out of the table, for the `HashMap` to delete it.
    @param isMovable false while the table is traversed, to keep the order of
    the other entries
    */
    /// ARENA: `nodeRef`: entry of the table.
    void remove(_HashMapNode *nodeRef, BOOLEAN isMovable);

    /**
    Leaves the buckets without entries, already deleted.
    */
    void empty();

    /**
    Deletes the buckets, already without entries, as in a new map.
    */
    void discard();
};

#endif
