//= References:                                                             =
//= [BAUM1991] Baum, D. R. et al. "Making Radiosity Usable: Automatic       =
//=     Preprocessing and Meshing Techniques for the Generation of Accurate =
//=     Radiosity Solutions". Computer Graphics 25(4), 1991, pp. 51-60.     =

#ifndef __SOLID_SKIN_GRID_PATCH_BUILDER__
#define __SOLID_SKIN_GRID_PATCH_BUILDER__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatchBuilder.h"

/**
Gives patches of good proportions, with three or four corners: for what
computes light over them, or draws them ([BAUM1991]).

A region with only right angles is divided in rectangles, by lines through all
its corners. The others are divided in triangles. A line that arrives to the
border of a region goes on in the next one of the same face, so a corner of a
region is a corner of its neighbors too. The lines that are only for the size
and the proportions do not leave their region.
*/
class SolidSkinGridPatchBuilder: public SolidSkinPatchBuilder {
  private:
    double largestSize;
    double largestProportion;
    double smallestSize;

    static void addPoints(const java::ArrayList<Vector2Dd> &ends, long source, java::ArrayList<Vector2Dd> &points,
        java::ArrayList<long> &sources);

  protected:
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> divide(
        const SolidSkinFace &face, double tolerance) const override;

  public:
    /**
    @param largestSize length of the longest side; 0 for any
    @param largestProportion times that a rectangle can be longer than its
    width; 0 for any
    @param smallestSize a side is not divided in parts shorter than this one to
    keep the proportion: two lines that are very near would fill the region
    */
    SolidSkinGridPatchBuilder(double largestSize, double largestProportion, double smallestSize):
        largestSize(largestSize), largestProportion(largestProportion), smallestSize(smallestSize) {}
};

#endif
