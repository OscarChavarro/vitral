//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionBuilder.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionRayWalk.h"

constexpr int BinarySpacePartitionSpatialIndex::DEFAULT_MAXIMUM_LEAF_SIZE;

BinarySpacePartitionSpatialIndex::BinarySpacePartitionSpatialIndex(const BinarySpacePartitionTree &tree,
    const java::ArrayList<double> &boxes, const java::ArrayList<int> &inUnboundedPrimitives):
    madeTree(nullptr), treeRef(&tree), objects(nullptr), bounds(AxisAlignedBoundingBox::empty())
{
    prepareBoxes(boxes, inUnboundedPrimitives);
    objects = new BinarySpacePartitionLeafObjects(tree, boundedBoxes);
}

BinarySpacePartitionSpatialIndex::BinarySpacePartitionSpatialIndex(const java::ArrayList<double> &boxes,
    const java::ArrayList<int> &inUnboundedPrimitives, int maximumLeafSize):
    madeTree(new BinarySpacePartitionTree()), treeRef(madeTree), objects(nullptr),
    bounds(AxisAlignedBoundingBox::empty())
{
    prepareBoxes(boxes, inUnboundedPrimitives);
    _BinarySpacePartitionBuilder(boundedBoxes, maximumLeafSize, *madeTree).build(bounds);
    objects = new BinarySpacePartitionLeafObjects(*madeTree, boundedBoxes);
}

BinarySpacePartitionSpatialIndex::~BinarySpacePartitionSpatialIndex()
{
    delete objects;
    delete madeTree;
}

void
BinarySpacePartitionSpatialIndex::prepareBoxes(const java::ArrayList<double> &boxes,
    const java::ArrayList<int> &inUnboundedPrimitives)
{
    const int count = (int)(boxes.size()/6);
    java::ArrayList<bool> unbounded(count);
    for ( int i = 0; i < count; i++ ) {
        unbounded.add(false);
    }
    for ( long i = 0; i < inUnboundedPrimitives.size(); i++ ) {
        const int primitive = inUnboundedPrimitives.get(i);
        if ( primitive >= 0 && primitive < count && !unbounded.get(primitive) ) {
            unbounded.set(primitive, true);
            unboundedPrimitives.add(primitive);
        }
    }
    const AxisAlignedBoundingBox none = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < count; i++ ) {
        const AxisAlignedBoundingBox box = unbounded.get(i) ? none : AxisAlignedBoundingBox(
            Vector3Dd(boxes.get(6*i), boxes.get(6*i + 1), boxes.get(6*i + 2)),
            Vector3Dd(boxes.get(6*i + 3), boxes.get(6*i + 4), boxes.get(6*i + 5)));
        for ( int k = 0; k < 6; k++ ) {
            boundedBoxes.add(k < 3 ? box.getMin().component(k) : box.getMax().component(k - 3));
        }
        bounds = bounds.enclosing(box);
    }
}

/**
The part of a ray that is in the box around the primitives
*/
bool
BinarySpacePartitionSpatialIndex::clip(const Ray &ray, double *entryRef, double *exitRef) const
{
    constexpr double ROUNDING = 1e-14;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double origin = ray.getOrigin().component(axis);
        const double direction = ray.getDirection().component(axis);
        const double low = bounds.getMin().component(axis);
        const double high = bounds.getMax().component(axis);
        const double margin = ROUNDING*(java::Math::abs(origin) + java::Math::abs(low) + java::Math::abs(high));
        const double toLow = low - margin - origin;
        const double toHigh = high + margin - origin;
        if ( direction == 0 ) {
            if ( toLow > 0 || toHigh < 0 ) {
                return false;
            }
            continue;
        }
        const double first = (direction > 0 ? toLow : toHigh)/direction;
        const double last = (direction > 0 ? toHigh : toLow)/direction;
        *entryRef = java::Math::max(*entryRef, first - ROUNDING*java::Math::abs(first));
        *exitRef = java::Math::min(*exitRef, last + ROUNDING*java::Math::abs(last));
    }
    return *entryRef <= *exitRef;
}

int
BinarySpacePartitionSpatialIndex::getNumberOfPrimitives() const
{
    return objects->getObjectCount();
}

int
BinarySpacePartitionSpatialIndex::getWorkspaceSize() const
{
    return objects->getObjectCount();
}

SpatialQueryResult
BinarySpacePartitionSpatialIndex::query(const Ray &ray, double minimumT, double maximumT, SpatialQueryMode mode,
    PrimitiveRayTest &test, SpatialIndexWorkspace &workspace) const
{
    _BinarySpacePartitionRayWalk walk(*treeRef, *objects, ray, minimumT, maximumT, mode, test, workspace);
    for ( long i = 0; i < unboundedPrimitives.size(); i++ ) {
        if ( walk.testPrimitive(unboundedPrimitives.get(i)) ) {
            return walk.getResult();
        }
    }
    double entry = minimumT;
    double exit = maximumT;
    if ( clip(ray, &entry, &exit) ) {
        workspace.beginMailboxQuery();
        walk.walk(entry, exit);
    }
    return walk.getResult();
}
