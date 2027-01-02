#ifndef __SOLID_SKIN_PATCH_BUILDER__
#define __SOLID_SKIN_PATCH_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatch.h"

class SolidSkin;
class SolidSkinFace;

/** Divides the regions of a skin into convex patches */
class SolidSkinPatchBuilder {
  protected:
    /**
    @return for each region of the face, its pieces: convex and counterclockwise
    */
    virtual ArrayList<ArrayList<ArrayList<Vector2Dd> > > divide(
        const SolidSkinFace &face, double tolerance) const = 0;

  public:
    virtual ~SolidSkinPatchBuilder() {}
    /**
    @return the patches of all the faces, in their order
    */
    ArrayList<SolidSkinPatch> build(const SolidSkin &skin) const;
};

#endif
