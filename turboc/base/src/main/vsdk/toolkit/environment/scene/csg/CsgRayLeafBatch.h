#ifndef __CSG_RAY_LEAF_BATCH__
#define __CSG_RAY_LEAF_BATCH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeaf.h"
// Borrowed leaf identities; owns snapshots of the classifications and paths.
// Leaves are pooled: clear keeps them, and acquire reuses their storage, so a
// batch reused across queries stops allocating once it has reached its size.
class CsgRayLeafBatch {
private:
    /// OWN: elements deleted in `CsgRayLeafBatch::~CsgRayLeafBatch`.
    ArrayList<CsgRayLeaf*> pool;
    long int count;
public:
    CsgRayLeafBatch();
    CsgRayLeafBatch(const CsgRayLeafBatch& other);
    CsgRayLeafBatch& operator=(const CsgRayLeafBatch& other);
    ~CsgRayLeafBatch();
    void clear();
    BOOLEAN add(const CsgRayLeaf& leaf);
    // Appends an empty leaf, or returns nullptr when storage is exhausted.
    /// BORROW (return): leaf of `pool`, or null; reused after `clear`; deleted with this batch;
    /// never deleted by the caller.
    CsgRayLeaf* acquire();
    long int size() const;
    /// BORROW (return): element of `pool`; never deleted by the caller.
    CsgRayLeaf* get(long int index);
    /// BORROW (return): element of `pool`; never deleted by the caller.
    const CsgRayLeaf* get(long int index) const;
};
#endif
