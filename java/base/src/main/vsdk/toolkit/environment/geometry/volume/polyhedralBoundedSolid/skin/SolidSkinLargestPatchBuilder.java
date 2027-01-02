package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Gives few patches, as large as possible: for what has a cost for each polygon,
and does not care about their proportions.

Each corner where a region is concave is removed by one cut, which goes on with
one of its two sides. The cuts that remove two of these corners go first, and
then the shortest ones.
*/
public class SolidSkinLargestPatchBuilder extends SolidSkinPatchBuilder
{
    @Override
    protected ArrayList<ArrayList<ArrayList<Vector2Dd>>> divide(SolidSkinFace faceRef, double tolerance)
    {
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> pieces = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for ( int i = 0; i < faceRef.getRegions().size(); i++ ) {
            ArrayList<ArrayList<Vector2Dd>> region = new ArrayList<ArrayList<Vector2Dd>>();
            for ( int j = 0; j < faceRef.getRegions().get(i).getContours().size(); j++ ) {
                region.add(_PlanarContours.straightened(
                    faceRef.getRegions().get(i).getContours().get(j), tolerance));
            }
            pieces.add(divideRegion(region, tolerance));
        }
        return pieces;
    }

    /// OWN: `region`: its lists are used up.
    private static ArrayList<ArrayList<Vector2Dd>> divideRegion(
        ArrayList<ArrayList<Vector2Dd>> region, double tolerance)
    {
        ArrayList<ArrayList<Vector2Dd>> pieces = new ArrayList<ArrayList<Vector2Dd>>();
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> pending = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        pending.add(region);
        while ( !pending.isEmpty() ) {
            ArrayList<ArrayList<Vector2Dd>> part = pending.remove(pending.size() - 1);
            _RegionCut cut = _RegionCut.findBest(part, tolerance);
            if ( cut != null ) {
                cut.apply(part, tolerance, pending);
            }
            else if ( part.size() == 1 ) {
                pieces.add(_PlanarContours.straightened(part.get(0), tolerance));
            }
            else {
                throw new ArithmeticException("A region with holes cannot be cut");
            }
        }
        return pieces;
    }
}
