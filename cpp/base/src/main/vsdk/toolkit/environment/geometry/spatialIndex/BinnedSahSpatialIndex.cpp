//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.txx"

BinnedSahSpatialIndex::BinnedSahSpatialIndex(
    const java::ArrayList<double> &boxes,
    const java::ArrayList<int> &inUnboundedPrimitives,
    const int maximumLeafSize,
    ArrayAllocator *inArrayAllocatorRef) :
    hierarchy(),
    unboundedPrimitives(),
    unbounded(),
    numberOfPrimitives(static_cast<int>(boxes.size() / 6))
{
    if ( inArrayAllocatorRef != nullptr ) {
        hierarchy.setArrayAllocator(inArrayAllocatorRef);
    }
    for ( int i = 0; i < numberOfPrimitives; i++ ) {
        unbounded.add(0);
    }
    for ( long int i = 0; i < inUnboundedPrimitives.size(); i++ ) {
        const int primitive = inUnboundedPrimitives.get(i);
        if ( primitive >= 0 && primitive < numberOfPrimitives && unbounded.get(primitive) == 0 ) {
            unbounded.get(primitive) = 1;
            unboundedPrimitives.add(primitive);
        }
    }

    // The hierarchy has only the bounded primitives, each with its id
    java::ArrayList<double> boundedBoxes;
    java::ArrayList<int> boundedPrimitives;
    for ( int i = 0; i < numberOfPrimitives; i++ ) {
        if ( unbounded.get(i) != 0 ) {
            continue;
        }
        for ( int k = 0; k < 6; k++ ) {
            boundedBoxes.add(boxes.get(6 * i + k));
        }
        boundedPrimitives.add(i);
    }
    hierarchy.build(boundedBoxes, maximumLeafSize);
    hierarchy.renumberPrimitives(boundedPrimitives);
}

BinnedSahSpatialIndex::~BinnedSahSpatialIndex()
{
}

int
BinnedSahSpatialIndex::getNumberOfPrimitives() const
{
    return numberOfPrimitives;
}

int
BinnedSahSpatialIndex::getWorkspaceSize() const
{
    return 0;
}

const BinnedSahHierarchy &
BinnedSahSpatialIndex::getHierarchy() const
{
    return hierarchy;
}

SpatialQueryResult
BinnedSahSpatialIndex::query(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode mode,
    PrimitiveRayTest &test,
    SpatialIndexWorkspace &workspace) const
{
    return queryWith<PrimitiveRayTest>(ray, minimumT, maximumT, mode, test, workspace);
}
