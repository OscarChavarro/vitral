#ifndef __BINARY_SPACE_PARTITION_SPATIAL_INDEX__
#define __BINARY_SPACE_PARTITION_SPATIAL_INDEX__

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
class BinarySpacePartitionSpatialIndex final : public SpatialIndex {
  public:
    static constexpr int DEFAULT_MAXIMUM_LEAF_SIZE = 4;

  private:
    /// OWN: the tree made for the boxes, or null if it is one of the program; deleted in the
    /// destructor.
    BinarySpacePartitionTree *madeTree;
    /// BORROW: `madeTree`, or the tree of the program, which must outlive this object; never
    /// deleted here.
    const BinarySpacePartitionTree *treeRef;
    java::ArrayList<int> unboundedPrimitives;
    // The box of each primitive, and an empty one for the unbounded ones
    java::ArrayList<double> boundedBoxes;
    /// OWN: deleted in the destructor.
    BinarySpacePartitionLeafObjects *objects;
    // Around all the primitives with a box
    AxisAlignedBoundingBox bounds;

    void prepareBoxes(const java::ArrayList<double> &boxes, const java::ArrayList<int> &inUnboundedPrimitives);
    bool clip(const Ray &ray, double *entryRef, double *exitRef) const;

  public:
    /**
    Over a finished tree of the program, of which only the first tree is used
    @param boxes six values for each primitive (minimum x, y, z, maximum x, y, z),
    padded by the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives the primitives without a box
    */
    /// BORROW: `tree`: kept in attribute `treeRef`; must outlive this object; never deleted here.
    BinarySpacePartitionSpatialIndex(const BinarySpacePartitionTree &tree, const java::ArrayList<double> &boxes,
        const java::ArrayList<int> &inUnboundedPrimitives);
    /**
    Over a new tree, made for the boxes
    @param maximumLeafSize a leaf with no more primitives is not divided
    */
    BinarySpacePartitionSpatialIndex(const java::ArrayList<double> &boxes,
        const java::ArrayList<int> &inUnboundedPrimitives, int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);
    ~BinarySpacePartitionSpatialIndex() final;
    BinarySpacePartitionSpatialIndex(const BinarySpacePartitionSpatialIndex &other) = delete;
    BinarySpacePartitionSpatialIndex &operator=(const BinarySpacePartitionSpatialIndex &other) = delete;

    const BinarySpacePartitionTree &getTree() const { return *treeRef; }
    /** The primitives of each leaf, without the unbounded ones */
    const BinarySpacePartitionLeafObjects &getObjects() const { return *objects; }

    int getNumberOfPrimitives() const final;
    int getWorkspaceSize() const final;
    SpatialQueryResult query(
        const Ray &ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        PrimitiveRayTest &test,
        SpatialIndexWorkspace &workspace) const final;
};

#endif
