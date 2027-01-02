#ifndef __SOLID_SKIN_PATCH__
#define __SOLID_SKIN_PATCH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/** A convex polygon of the skin of a solid */
class SolidSkinPatch {
  private:
    int slot;
    int face;
    int region;
    Vector3Dd normal;
    ArrayList<Vector3Dd> corners;

  public:
    // Only used by the elements of a list
    SolidSkinPatch(): slot(0), face(0), region(0) {}
    /**
    @param face index of its face in the skin
    @param region index of its region in the face
    @param corners counterclockwise, seen from the side of the normal
    */
    SolidSkinPatch(int slot, int face, int region, const Vector3Dd &normal,
        const ArrayList<Vector3Dd> &corners):
        slot(slot), face(face), region(region), normal(normal), corners(corners) {}

    int getSlot() const { return slot; }
    int getFace() const { return face; }
    int getRegion() const { return region; }
    const Vector3Dd &getNormal() const { return normal; }
    const ArrayList<Vector3Dd> &getCorners() const { return corners; }
};

#endif
