#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionRayWalk.h"

_BinarySpacePartitionRayWalk::_BinarySpacePartitionRayWalk(const BinarySpacePartitionTree &tree,
    const BinarySpacePartitionLeafObjects &objects, const Ray &ray, double minimumT, double maximumT,
    SpatialQueryMode::Value mode, PrimitiveRayTest &test, SpatialIndexWorkspace &workspace):
    tree(tree), objects(objects), ray(ray), test(test), workspace(workspace), mode(mode), minimumT(minimumT),
    nearestT(maximumT)
{
}

BOOLEAN
_BinarySpacePartitionRayWalk::testPrimitive(int primitive)
{
    double hitT;
    workspace.addPrimitiveTests(1);
    if ( !test.test(primitive, minimumT, nearestT, &hitT) ) {
        return FALSE;
    }
    nearestT = hitT;
    result = SpatialQueryResult(primitive, hitT);
    return mode == SpatialQueryMode::ANY_HIT;
}

BOOLEAN
_BinarySpacePartitionRayWalk::testList(int list)
{
    const int count = objects.getCount(list);
    for ( int i = 0; i < count; i++ ) {
        const int primitive = objects.getObject(list, i);
        if ( workspace.firstVisit(primitive) && testPrimitive(primitive) ) {
            return TRUE;
        }
    }
    return FALSE;
}

static double
sumOfSizes(const Vector3Dd &a, const Vector3Dd &b)
{
    return Math::abs(a.x()*b.x()) + Math::abs(a.y()*b.y()) + Math::abs(a.z()*b.z());
}

void
_BinarySpacePartitionRayWalk::walk(double entry, double exit)
{
    exit = Math::min(exit, nearestT);
    if ( exit < entry ) {
        return;
    }
    const BinarySpacePartitionElement root = tree.getRoot();
    if ( root.isNode() ) {
        walk(root.getIndex(), entry, exit);
    } else {
        testList(0);
    }
}

/**
What is at a side of a node
*/
BOOLEAN
_BinarySpacePartitionRayWalk::walkSide(int node, int side, double entry, double exit)
{
    const int list = objects.getList(node, side);
    if ( list == BinarySpacePartitionLeafObjects::NO_LIST ) {
        return walk(tree.getChild(BinarySpacePartitionElement::ofNode(node), side).getIndex(), entry, exit);
    }
    return testList(list);
}

/**
The part of the ray from `entry` to `exit`, in the branch of a node
@return as `testPrimitive`
*/
BOOLEAN
_BinarySpacePartitionRayWalk::walk(int node, double entry, double exit)
{
    const double ROUNDING = 1e-14;
    workspace.addNodeVisits(1);

    // The height over the plane is `atOrigin + slope*t`, and its error, `error + errorSlope*t`
    const InfinitePlane &plane = tree.getPlaneOf(BinarySpacePartitionElement::ofNode(node));
    const Vector3Dd normal = plane.getCoefficients();
    const double atOrigin = normal.dotProduct(ray.getOrigin()) + plane.getConstantCoefficient();
    const double slope = normal.dotProduct(ray.getDirection());
    const double error = ROUNDING*(sumOfSizes(normal, ray.getOrigin()) +
        Math::abs(plane.getConstantCoefficient()));
    const double errorSlope = ROUNDING*sumOfSizes(normal, ray.getDirection());
    const double first = atOrigin + slope*entry;
    const double last = atOrigin + slope*exit;
    const double firstError = error + errorSlope*entry;
    const double lastError = error + errorSlope*exit;
    if ( first > firstError && last > lastError ) {
        return walkSide(node, 0, entry, exit);
    }
    if ( first < -firstError && last < -lastError ) {
        return walkSide(node, 1, entry, exit);
    }

    // Without a crossing, as in a ray along the plane, each side has all the part. The division by
    // zero stops a program of Turbo C++ 3.0
    double nearExit = exit;
    double farEntry = entry;
    if ( slope != 0 ) {
        const double crossing = -atOrigin/slope;
        const double margin = (error + errorSlope*Math::abs(crossing))/Math::abs(slope);
        nearExit = crossing + margin < exit ? Math::max(crossing + margin, entry) : exit;
        farEntry = crossing - margin > entry ? Math::min(crossing - margin, exit) : entry;
    }
    const int nearSide = slope < 0 ? 0 : 1;
    if ( walkSide(node, nearSide, entry, nearExit) ) {
        return TRUE;
    }
    // A hit at the entry can still be the one that the test prefers
    const double farExit = Math::min(exit, nearestT);
    return farEntry <= farExit && walkSide(node, 1 - nearSide, farEntry, farExit);
}
