#ifndef __SOLID_SKIN_FACE__
#define __SOLID_SKIN_FACE__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinRegion.h"

/** A face of a solid and its division into regions */
class SolidSkinFace {
  private:
    int id;
    SolidSkinPlane plane;
    java::ArrayList<java::ArrayList<Vector2Dd>> contours;
    java::ArrayList<SolidSkinRegion> regions;

  public:
    // Only used by the elements of a list
    SolidSkinFace(): id(0) {}
    /**
    @param id the one that the face has in its solid
    */
    SolidSkinFace(int id, const SolidSkinPlane &plane, const java::ArrayList<java::ArrayList<Vector2Dd>> &contours,
        const java::ArrayList<SolidSkinRegion> &regions):
        id(id), plane(plane), contours(contours), regions(regions) {}

    int getId() const { return id; }
    const SolidSkinPlane &getPlane() const { return plane; }
    const java::ArrayList<java::ArrayList<Vector2Dd>> &getContours() const { return contours; }
    const java::ArrayList<SolidSkinRegion> &getRegions() const { return regions; }
};

#endif
