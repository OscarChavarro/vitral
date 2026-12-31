#ifndef ___BSP_LEAF__
#define ___BSP_LEAF__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
A leaf of a `BinarySpacePartitionTree`: the part of space on the given sides of
all the planes of its branch, which is a convex cell. The box can be larger
than the cell.
Immutable value.
*/
class _BinarySpacePartitionLeaf {
  private:
    AxisAlignedBoundingBox bounds;

  public:
    // Only used by ArrayList
    _BinarySpacePartitionLeaf() {}
    explicit _BinarySpacePartitionLeaf(const AxisAlignedBoundingBox &bounds): bounds(bounds) {}

    const AxisAlignedBoundingBox &getBounds() const { return bounds; }
};

#endif
