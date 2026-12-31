#ifndef __BSP_SPATIAL_INDEX__
#define __BSP_SPATIAL_INDEX__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.h"

/**
`SpatialIndex` over a `BinarySpacePartitionTree` whose leaves have lists of
primitives (`BinarySpacePartitionLeafObjects`). A query goes down the tree with
the ray, visits the leaves in the order in which the ray enters them, and ends
when the accepted hit is before the next one. A primitive that is in several
leaves is tested once (the mailbox of the workspace, with an entry for each
primitive).

The tree can be one that the program has already, with planes in any direction,
as the one of a map; or one that is made for the boxes of the primitives, with
planes across the axes, where the surface area heuristic says ([WALD2007]).

Unbounded primitives are in no leaf: every query tests them first, as
`BinnedSahSpatialIndex` does.
*/
class BinarySpacePartitionSpatialIndex : public SpatialIndex {
  public:
    enum { DEFAULT_MAXIMUM_LEAF_SIZE = 4 };

  private:
    /// OWN: the tree made for the boxes, or null if it is one of the program; deleted in the
    /// destructor.
    BinarySpacePartitionTree *madeTree;
    /// BORROW: `madeTree`, or the tree of the program, which must outlive this object; never
    /// deleted here.
    const BinarySpacePartitionTree *treeRef;
    ArrayList<int> unboundedPrimitives;
    // The box of each primitive, and an empty one for the unbounded ones
    ArrayList<double> boundedBoxes;
    /// OWN: deleted in the destructor.
    BinarySpacePartitionLeafObjects *objects;
    // Around all the primitives with a box
    AxisAlignedBoundingBox bounds;

    void prepareBoxes(const ArrayList<double> &boxes, const ArrayList<int> &inUnboundedPrimitives);
    /// BORROW: `entryRef`, `exitRef`: valid during the call; never deleted here.
    BOOLEAN clip(const Ray &ray, double *entryRef, double *exitRef) const;

    // Not copyable: declared and not defined
    BinarySpacePartitionSpatialIndex(const BinarySpacePartitionSpatialIndex &other);
    BinarySpacePartitionSpatialIndex &operator=(const BinarySpacePartitionSpatialIndex &other);

  public:
    /**
    Over a finished tree of the program, of which only the first tree is used
    @param boxes six values for each primitive (minimum x, y, z, maximum x, y, z),
    padded by the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives the primitives without a box
    */
    /// BORROW: `tree`: kept in attribute `treeRef`; must outlive this object; never deleted here.
    BinarySpacePartitionSpatialIndex(const BinarySpacePartitionTree &tree, const ArrayList<double> &boxes,
        const ArrayList<int> &inUnboundedPrimitives);
    /**
    Over a new tree, made for the boxes
    @param maximumLeafSize a leaf with no more primitives is not divided
    */
    BinarySpacePartitionSpatialIndex(const ArrayList<double> &boxes,
        const ArrayList<int> &inUnboundedPrimitives, int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);
    virtual ~BinarySpacePartitionSpatialIndex();

    const BinarySpacePartitionTree &getTree() const { return *treeRef; }
    /** The primitives of each leaf, without the unbounded ones */
    const BinarySpacePartitionLeafObjects &getObjects() const { return *objects; }

    virtual int getNumberOfPrimitives() const;
    virtual int getWorkspaceSize() const;
    virtual SpatialQueryResult query(
        const Ray &ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode::Value mode,
        PrimitiveRayTest &test,
        SpatialIndexWorkspace &workspace) const;
};

#endif
