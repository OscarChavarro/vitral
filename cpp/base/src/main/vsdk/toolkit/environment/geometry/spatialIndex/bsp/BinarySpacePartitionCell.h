#ifndef __BINARY_SPACE_PARTITION_CELL__
#define __BINARY_SPACE_PARTITION_CELL__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionWall.h"

/**
The convex polyhedron of a part of a `BinarySpacePartitionTree`: what the
planes of a branch leave of the box of its root. The tree has it only
implicitly, and the program makes it when it needs it.

Each wall is a convex polygon, with its corners counterclockwise for who looks
from out of the cell, and the index of the plane of the tree that made it, or
`NO_PLANE` if it is a side of the box.

The tolerance is a length, in the units of the scene. What is nearer than it to
a plane is on the plane, so a plane that only touches a cell does not cut it, and
a wall that is thinner disappears. A cell that is thinner is empty.
Immutable value.
*/
class BinarySpacePartitionCell final {
  public:
    /** The plane of the walls that are of the box */
    static constexpr int NO_PLANE = -1;

  private:
    double tolerance;
    java::ArrayList<_BinarySpacePartitionWall> walls;

    explicit BinarySpacePartitionCell(double tolerance);
    bool goesOver(const Vector3Dd &normal, double distance) const;
    BinarySpacePartitionCell cut(const Vector3Dd &normal, double distance, int planeIndex) const;
    java::ArrayList<Vector3Dd> getSection(const Vector3Dd &normal, double distance) const;
    java::ArrayList<Vector3Dd> clip(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
        double distance) const;
    bool isThin(const java::ArrayList<Vector3Dd> &polygon) const;

  public:
    /** @throws IllegalArgumentException if the tolerance is not positive, as the next one */
    static BinarySpacePartitionCell ofBox(const AxisAlignedBoundingBox &box, double tolerance);
    /**
    What the branch from the root to a node or to a leaf leaves of the box of
    that root. A leaf that several nodes share is not a convex cell: this is the
    part of its parent, and `cut` gives the one of any other node.
    */
    static BinarySpacePartitionCell ofElement(const BinarySpacePartitionTree &tree,
        const BinarySpacePartitionElement &element, double tolerance);

    /**
    The part of this cell that is at a side of the plane of a node
    @param side 0 for the front of the plane, 1 for its back
    @throws IllegalArgumentException if the plane has no normal, as the next one
    */
    BinarySpacePartitionCell cut(const BinarySpacePartitionTree &tree, const BinarySpacePartitionElement &node,
        int side) const;
    /**
    The part of a plane that is inside, counterclockwise for who looks at its
    front. It has no corners if the plane does not enter the cell
    */
    java::ArrayList<Vector3Dd> getSection(const InfinitePlane &plane) const;

    bool isEmpty() const { return walls.isEmpty(); }
    int getWallCount() const { return (int)walls.size(); }
    /** The unit normal of a wall, to out of the cell */
    const Vector3Dd &getWallNormal(int wall) const { return walls.get(wall).getNormal(); }
    int getWallPlaneIndex(int wall) const { return walls.get(wall).getPlaneIndex(); }
    const java::ArrayList<Vector3Dd> &getWallPolygon(int wall) const { return walls.get(wall).getPolygon(); }

    /** The box around it, or `AxisAlignedBoundingBox::empty()` if it is empty */
    AxisAlignedBoundingBox getBounds() const;
    double getVolume() const;
};

#endif
