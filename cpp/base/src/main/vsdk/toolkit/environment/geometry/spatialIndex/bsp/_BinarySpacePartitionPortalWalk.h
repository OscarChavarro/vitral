#ifndef __BINARY_SPACE_PARTITION_PORTAL_WALK__
#define __BINARY_SPACE_PARTITION_PORTAL_WALK__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionPortal.h"

/**
The leaves where the lines through one portal go, for
`BinarySpacePartitionReachability`.
Mutable: it lives as long as the search of its portal.
*/
class _BinarySpacePartitionPortalWalk final {
  private:
    /** Of the tolerance: what a corner can be at the other side of a plane that separates two polygons */
    static const double SLACK;

    /// BORROW: of the caller; must outlive this object; never deleted here.
    const java::ArrayList<_BinarySpacePartitionPortal> &portals;
    /// For each leaf, the portals that go out of it
    /// BORROW: of the caller; must outlive this object; never deleted here.
    const java::ArrayList<java::ArrayList<int>> &exits;
    /// For each portal, the leaves that are not discarded yet
    /// BORROW: of the caller; must outlive this object; never deleted here.
    const java::ArrayList<BinarySpacePartitionLeafSet> &candidates;
    double tolerance;
    BinarySpacePartitionLeafSet reached;

    void visit(const _BinarySpacePartitionPortal &first, int leaf, const java::ArrayList<Vector3Dd> &source,
        const java::ArrayList<Vector3Dd> &previous, const BinarySpacePartitionLeafSet &possible);
    java::ArrayList<Vector3Dd> clipToLines(const java::ArrayList<Vector3Dd> &source,
        const java::ArrayList<Vector3Dd> &middle, const java::ArrayList<Vector3Dd> &target) const;
    java::ArrayList<Vector3Dd> clipToSeparators(const java::ArrayList<Vector3Dd> &edges,
        const java::ArrayList<Vector3Dd> &corners, double side, const java::ArrayList<Vector3Dd> &target) const;
    bool isOver(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal, double distance) const;
    int getSideOf(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal, double distance) const;

  public:
    _BinarySpacePartitionPortalWalk(const java::ArrayList<_BinarySpacePartitionPortal> &portals,
        const java::ArrayList<java::ArrayList<int>> &exits,
        const java::ArrayList<BinarySpacePartitionLeafSet> &candidates, double tolerance, int leafCount);

    /** Called once */
    void start(int portal);
    const BinarySpacePartitionLeafSet &getReached() const { return reached; }
};

#endif
