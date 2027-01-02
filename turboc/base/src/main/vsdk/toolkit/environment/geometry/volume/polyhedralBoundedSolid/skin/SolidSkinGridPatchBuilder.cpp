#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinGridPatchBuilder.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_RegionGrid.h"

ArrayList<ArrayList<ArrayList<Vector2Dd> > >
SolidSkinGridPatchBuilder::divide(const SolidSkinFace &face, double tolerance) const
{
    ArrayList<_RegionGrid> grids;
    ArrayList<Vector2Dd> points;
    ArrayList<long> sources;
    long i;
    for ( i = 0; i < face.getRegions().size(); i++ ) {
        ArrayList<Vector2Dd> ends;
        grids.add(_RegionGrid(face.getRegions().get(i).getContours(), tolerance, ends));
        addPoints(ends, i, points, sources);
    }

    // Each point of a border is given to the other regions that have it
    for ( i = 0; i < points.size(); i++ ) {
        for ( long j = 0; j < grids.size(); j++ ) {
            if ( j != sources.get(i) ) {
                ArrayList<Vector2Dd> ends;
                const Vector2Dd point = points.get(i);
                grids.get(j).addBorderPoint(point, ends);
                addPoints(ends, j, points, sources);
            }
        }
    }

    ArrayList<ArrayList<ArrayList<Vector2Dd> > > pieces;
    for ( i = 0; i < grids.size(); i++ ) {
        pieces.add(grids.get(i).divide(largestSize, largestProportion, smallestSize));
    }
    return pieces;
}

void
SolidSkinGridPatchBuilder::addPoints(const ArrayList<Vector2Dd> &ends, long source,
    ArrayList<Vector2Dd> &points, ArrayList<long> &sources)
{
    for ( long i = 0; i < ends.size(); i++ ) {
        points.add(ends.get(i));
        sources.add(source);
    }
}
