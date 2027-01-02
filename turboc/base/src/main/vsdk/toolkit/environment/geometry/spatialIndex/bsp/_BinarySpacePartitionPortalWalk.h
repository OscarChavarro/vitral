#ifndef __BSP_PORTAL_WALK__
#define __BSP_PORTAL_WALK__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionPortal.h"

/**
The leaves where the lines through one portal go, for
`BinarySpacePartitionReachability`.
Mutable: it lives as long as the search of its portal.

C++ port note: `visit` calls itself once for each portal of a way, so the stack
limits how many leaves a line can cross.
*/
class _BinarySpacePartitionPortalWalk {
  private:
    /** Of the tolerance: what a corner can be at the other side of a plane that separates two polygons */
    static const double SLACK;

    /// BORROW: of the caller; must outlive this object; never deleted here.
    const ArrayList<_BinarySpacePartitionPortal> &portals;
    /// For each leaf, the portals that go out of it
    /// BORROW: of the caller; must outlive this object; never deleted here.
    const ArrayList<ArrayList<int> > &exits;
    /// For each portal, the leaves that are not discarded yet
    /// BORROW: of the caller; must outlive this object; never deleted here.
    const ArrayList<BinarySpacePartitionLeafSet> &candidates;
    double tolerance;
    BinarySpacePartitionLeafSet reached;

    void visit(const _BinarySpacePartitionPortal &first, int leaf, const ArrayList<Vector3Dd> &source,
        const ArrayList<Vector3Dd> &previous, const BinarySpacePartitionLeafSet &possible);
    ArrayList<Vector3Dd> clipToLines(const ArrayList<Vector3Dd> &source,
        const ArrayList<Vector3Dd> &middle, const ArrayList<Vector3Dd> &target) const;
    ArrayList<Vector3Dd> clipToSeparators(const ArrayList<Vector3Dd> &edges,
        const ArrayList<Vector3Dd> &corners, double side, const ArrayList<Vector3Dd> &target) const;
    BOOLEAN isOver(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal, double distance) const;
    int getSideOf(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal, double distance) const;

  public:
    _BinarySpacePartitionPortalWalk(const ArrayList<_BinarySpacePartitionPortal> &portals,
        const ArrayList<ArrayList<int> > &exits,
        const ArrayList<BinarySpacePartitionLeafSet> &candidates, double tolerance, int leafCount);

    /** Called once */
    void start(int portal);
    const BinarySpacePartitionLeafSet &getReached() const { return reached; }
};

#endif
