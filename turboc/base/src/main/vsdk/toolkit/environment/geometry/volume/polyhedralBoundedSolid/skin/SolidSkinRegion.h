#ifndef __SOLID_SKIN_REGION__
#define __SOLID_SKIN_REGION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

/** A connected part of a face of a solid, which belongs to one slot */
class SolidSkinRegion {
  private:
    int slot;
    // The outline, counterclockwise, and then its holes, clockwise. A corner
    // can be in the middle of a straight side, where another region has one
    ArrayList<ArrayList<Vector2Dd> > contours;

  public:
    // Only used by the elements of a list
    SolidSkinRegion(): slot(0) {}
    SolidSkinRegion(int slot, const ArrayList<ArrayList<Vector2Dd> > &contours):
        slot(slot), contours(contours) {}

    /**
    @return the slot, or `SolidSkin::UNCLAIMED`
    */
    int getSlot() const { return slot; }
    /**
    @return in the coordinates of the plane of the face
    */
    const ArrayList<ArrayList<Vector2Dd> > &getContours() const { return contours; }
    double getArea() const;
};

#endif
