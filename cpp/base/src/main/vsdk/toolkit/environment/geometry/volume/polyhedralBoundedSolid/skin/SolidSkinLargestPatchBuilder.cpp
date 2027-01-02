#include "java/lang/ArithmeticException.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinLargestPatchBuilder.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionCut.h"

java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>>
SolidSkinLargestPatchBuilder::divide(const SolidSkinFace &face, double tolerance) const
{
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> pieces;
    for ( long i = 0; i < face.getRegions().size(); i++ ) {
        const java::ArrayList<java::ArrayList<Vector2Dd>> &contours = face.getRegions().get(i).getContours();
        java::ArrayList<java::ArrayList<Vector2Dd>> region;
        for ( long j = 0; j < contours.size(); j++ ) {
            region.add(_PlanarContours::straightened(contours.get(j), tolerance));
        }
        pieces.add(divideRegion(region, tolerance));
    }
    return pieces;
}

java::ArrayList<java::ArrayList<Vector2Dd>>
SolidSkinLargestPatchBuilder::divideRegion(const java::ArrayList<java::ArrayList<Vector2Dd>> &region,
    double tolerance)
{
    java::ArrayList<java::ArrayList<Vector2Dd>> pieces;
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> pending;
    pending.add(region);
    while ( !pending.isEmpty() ) {
        const java::ArrayList<java::ArrayList<Vector2Dd>> part = pending.remove(pending.size() - 1);
        _RegionCut cut;
        if ( _RegionCut::findBest(part, tolerance, cut) ) {
            cut.apply(part, tolerance, pending);
        }
        else if ( part.size() == 1 ) {
            pieces.add(_PlanarContours::straightened(part.get(0), tolerance));
        }
        else {
            throw java::ArithmeticException("A region with holes cannot be cut");
        }
    }
    return pieces;
}
