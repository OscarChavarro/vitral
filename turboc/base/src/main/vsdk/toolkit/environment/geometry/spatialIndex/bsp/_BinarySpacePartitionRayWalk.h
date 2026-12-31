#ifndef ___BSP_RAY_WALK__
#define ___BSP_RAY_WALK__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.h"

/**
One query of a `BinarySpacePartitionSpatialIndex`: the way of a ray through the
leaves of its tree, and the hit accepted so far.

The planes are not exact for a ray, because its points and their distances are
rounded: near a plane, the ray is at both sides.
Mutable: it lives as long as its query.

C++ port note: `walk` calls itself once for each level of the tree, with some
300 bytes of stack in each one. The tree of `_BinarySpacePartitionBuilder` has
no more than 38 levels.
*/
class _BinarySpacePartitionRayWalk {
  private:
    /// BORROW: tree of the index; must outlive this object; never deleted here.
    const BinarySpacePartitionTree &tree;
    /// BORROW: lists of the index; must outlive this object; never deleted here.
    const BinarySpacePartitionLeafObjects &objects;
    /// BORROW: ray of the caller of the query; must outlive this object; never deleted here.
    const Ray &ray;
    /// BORROW: exact test of the caller of the query; must outlive this object; never deleted here.
    PrimitiveRayTest &test;
    /// BORROW: workspace of the caller of the query; must outlive this object; never deleted here.
    SpatialIndexWorkspace &workspace;
    SpatialQueryMode::Value mode;
    double minimumT;
    double nearestT;
    SpatialQueryResult result;

    BOOLEAN testList(int list);
    BOOLEAN walk(int node, double entry, double exit);
    BOOLEAN walkSide(int node, int side, double entry, double exit);

  public:
    _BinarySpacePartitionRayWalk(const BinarySpacePartitionTree &tree, const BinarySpacePartitionLeafObjects &objects,
        const Ray &ray, double minimumT, double maximumT, SpatialQueryMode::Value mode, PrimitiveRayTest &test,
        SpatialIndexWorkspace &workspace);

    /** @return true if the query ends: any hit is good, and there is one */
    BOOLEAN testPrimitive(int primitive);
    /** The part of the ray from `entry` to `exit`, in the whole tree */
    void walk(double entry, double exit);

    const SpatialQueryResult &getResult() const { return result; }
};

#endif
