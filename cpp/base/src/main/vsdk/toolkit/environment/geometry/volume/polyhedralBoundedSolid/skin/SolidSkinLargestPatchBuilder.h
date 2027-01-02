#ifndef __SOLID_SKIN_LARGEST_PATCH_BUILDER__
#define __SOLID_SKIN_LARGEST_PATCH_BUILDER__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatchBuilder.h"

/**
Gives few patches, as large as possible: for what has a cost for each polygon,
and does not care about their proportions.

Each corner where a region is concave is removed by one cut, which goes on with
one of its two sides. The cuts that remove two of these corners go first, and
then the shortest ones.
*/
class SolidSkinLargestPatchBuilder: public SolidSkinPatchBuilder {
  private:
    static java::ArrayList<java::ArrayList<Vector2Dd>> divideRegion(
        const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance);

  protected:
    java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> divide(
        const SolidSkinFace &face, double tolerance) const override;
};

#endif
