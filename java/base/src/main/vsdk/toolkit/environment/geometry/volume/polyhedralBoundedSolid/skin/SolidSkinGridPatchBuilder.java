package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Gives patches of good proportions, with three or four corners: for what
computes light over them, or draws them.

A region with only right angles is divided in rectangles, by lines through all
its corners. The others are divided in triangles. A line that arrives to the
border of a region goes on in the next one of the same face, so a corner of a
region is a corner of its neighbors too. The lines that are only for the size
and the proportions do not leave their region.

References:
[BAUM1991] Baum, D. R. et al. "Making Radiosity Usable: Automatic Preprocessing
    and Meshing Techniques for the Generation of Accurate Radiosity Solutions".
    Computer Graphics 25(4), 1991, pp. 51-60.
*/
public class SolidSkinGridPatchBuilder extends SolidSkinPatchBuilder
{
    private final double largestSize;
    private final double largestProportion;
    private final double smallestSize;

    /**
    @param largestSize length of the longest side; 0 for any
    @param largestProportion times that a rectangle can be longer than its
    width; 0 for any
    @param smallestSize a side is not divided in parts shorter than this one to
    keep the proportion: two lines that are very near would fill the region
    */
    public SolidSkinGridPatchBuilder(double largestSize, double largestProportion, double smallestSize)
    {
        this.largestSize = largestSize;
        this.largestProportion = largestProportion;
        this.smallestSize = smallestSize;
    }

    @Override
    protected ArrayList<ArrayList<ArrayList<Vector2Dd>>> divide(SolidSkinFace faceRef, double tolerance)
    {
        ArrayList<_RegionGrid> grids = new ArrayList<_RegionGrid>();
        ArrayList<Vector2Dd> points = new ArrayList<Vector2Dd>();
        ArrayList<Integer> sources = new ArrayList<Integer>();
        for ( int i = 0; i < faceRef.getRegions().size(); i++ ) {
            ArrayList<Vector2Dd> ends = new ArrayList<Vector2Dd>();
            grids.add(new _RegionGrid(faceRef.getRegions().get(i).getContours(), tolerance, ends));
            addPoints(ends, i, points, sources);
        }

        // Each point of a border is given to the other regions that have it
        for ( int i = 0; i < points.size(); i++ ) {
            for ( int j = 0; j < grids.size(); j++ ) {
                if ( j != sources.get(i) ) {
                    ArrayList<Vector2Dd> ends = new ArrayList<Vector2Dd>();
                    grids.get(j).addBorderPoint(points.get(i), ends);
                    addPoints(ends, j, points, sources);
                }
            }
        }

        ArrayList<ArrayList<ArrayList<Vector2Dd>>> pieces = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for ( int i = 0; i < grids.size(); i++ ) {
            pieces.add(grids.get(i).divide(largestSize, largestProportion, smallestSize));
        }
        return pieces;
    }

    /// BORROW: `ends`, `points`, `sources`: valid during the call.
    private static void addPoints(
        ArrayList<Vector2Dd> ends, int source, ArrayList<Vector2Dd> points, ArrayList<Integer> sources)
    {
        for ( int i = 0; i < ends.size(); i++ ) {
            points.add(ends.get(i));
            sources.add(source);
        }
    }
}
