//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.txx"

BinnedSahSpatialIndex::BinnedSahSpatialIndex(
    const java::ArrayList<double> &boxes,
    const java::ArrayList<int> &inUnboundedPrimitives,
    const int maximumLeafSize,
    ArrayAllocator *inArrayAllocator) :
    hierarchy(),
    unboundedPrimitives(),
    unbounded(),
    numberOfPrimitives(static_cast<int>(boxes.size() / 6))
{
    if ( inArrayAllocator != nullptr ) {
        hierarchy.setArrayAllocator(inArrayAllocator);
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

    // An unbounded primitive gets an empty box: the hierarchy never reaches it
    java::ArrayList<double> boundedBoxes;
    for ( int i = 0; i < numberOfPrimitives; i++ ) {
        for ( int k = 0; k < 6; k++ ) {
            boundedBoxes.add(unbounded.get(i) != 0 ? (k < 3 ? 1.0 : -1.0) : boxes.get(6 * i + k));
        }
    }
    hierarchy.build(boundedBoxes, maximumLeafSize);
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
