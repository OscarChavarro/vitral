#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinGridPatchBuilder.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionGrid.h"

java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>>
SolidSkinGridPatchBuilder::divide(const SolidSkinFace &face, double tolerance) const
{
    java::ArrayList<_RegionGrid> grids;
    java::ArrayList<Vector2Dd> points;
    java::ArrayList<long> sources;
    for ( long i = 0; i < face.getRegions().size(); i++ ) {
        java::ArrayList<Vector2Dd> ends;
        grids.add(_RegionGrid(face.getRegions().get(i).getContours(), tolerance, ends));
        addPoints(ends, i, points, sources);
    }

    // Each point of a border is given to the other regions that have it
    for ( long i = 0; i < points.size(); i++ ) {
        for ( long j = 0; j < grids.size(); j++ ) {
            if ( j != sources.get(i) ) {
                java::ArrayList<Vector2Dd> ends;
                const Vector2Dd point = points.get(i);
                grids.get(j).addBorderPoint(point, ends);
                addPoints(ends, j, points, sources);
            }
        }
    }

    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> pieces;
    for ( long i = 0; i < grids.size(); i++ ) {
        pieces.add(grids.get(i).divide(largestSize, largestProportion, smallestSize));
    }
    return pieces;
}

void
SolidSkinGridPatchBuilder::addPoints(const java::ArrayList<Vector2Dd> &ends, long source,
    java::ArrayList<Vector2Dd> &points, java::ArrayList<long> &sources)
{
    for ( long i = 0; i < ends.size(); i++ ) {
        points.add(ends.get(i));
        sources.add(source);
    }
}
