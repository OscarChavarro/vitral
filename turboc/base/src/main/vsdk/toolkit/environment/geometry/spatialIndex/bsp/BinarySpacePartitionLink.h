#ifndef __BSP_LINK__
#define __BSP_LINK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A part of the boundary between two leaves of a `BinarySpacePartitionTree`: a
convex polygon in the plane of a node, with one leaf at each side. All of it is
open, or the same polygons of the scene cover all of it.
It does not change after it is made.
*/
class BinarySpacePartitionLink {
  private:
    ArrayList<Vector3Dd> corners;
    int nodeIndex;
    int frontLeaf;
    int backLeaf;
    ArrayList<int> polygons;

  public:
    // Only used by ArrayList
    BinarySpacePartitionLink(): nodeIndex(0), frontLeaf(0), backLeaf(0) {}
    /**
    @param corners counterclockwise for who looks from the front of the plane
    @param nodeIndex the node whose plane has it: several nodes can have the same plane
    @param polygons the ones that cover it, from the lowest index
    */
    BinarySpacePartitionLink(const ArrayList<Vector3Dd> &corners, int nodeIndex, int frontLeaf, int backLeaf,
        const ArrayList<int> &polygons):
        corners(corners), nodeIndex(nodeIndex), frontLeaf(frontLeaf), backLeaf(backLeaf), polygons(polygons) {}

    const ArrayList<Vector3Dd> &getCorners() const { return corners; }
    int getNodeIndex() const { return nodeIndex; }
    /** @param side 0 for the leaf at the front of the plane, 1 for the one at its back */
    int getLeaf(int side) const { return side == 0 ? frontLeaf : backLeaf; }
    /** The leaf at the other side, for who is in one of the two */
    int getOtherLeaf(int leaf) const { return leaf == frontLeaf ? backLeaf : frontLeaf; }
    const ArrayList<int> &getPolygons() const { return polygons; }
    /** No polygon covers it */
    BOOLEAN isOpen() const { return polygons.isEmpty(); }
};

#endif
