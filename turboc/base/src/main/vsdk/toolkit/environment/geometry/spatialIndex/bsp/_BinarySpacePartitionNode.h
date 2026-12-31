#ifndef ___BSP_NODE__
#define ___BSP_NODE__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
A node of a `BinarySpacePartitionTree`: a plane, by its index, what is on each
one of its sides, and a box around all of it.
Immutable value.
*/
class _BinarySpacePartitionNode {
  private:
    int planeIndex;
    BinarySpacePartitionElement children[2];
    AxisAlignedBoundingBox bounds;

  public:
    // Only used by ArrayList
    _BinarySpacePartitionNode(): planeIndex(0) {}
    _BinarySpacePartitionNode(int planeIndex, const BinarySpacePartitionElement &front,
        const BinarySpacePartitionElement &back, const AxisAlignedBoundingBox &bounds):
        planeIndex(planeIndex), bounds(bounds)
    {
        children[0] = front;
        children[1] = back;
    }

    int getPlaneIndex() const { return planeIndex; }
    /** @param side 0 for the front of the plane, 1 for its back */
    const BinarySpacePartitionElement &getChild(int side) const { return children[side]; }
    const AxisAlignedBoundingBox &getBounds() const { return bounds; }
};

#endif
