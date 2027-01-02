#ifndef __SOLID_SURFACE_CLAIM__
#define __SOLID_SURFACE_CLAIM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Says that the surface of a solid, where it is in a polygon and looks to the
side of its normal, belongs to a slot. It can be larger than the surface:
only the solid says what exists.
*/
class SolidSurfaceClaim {
  private:
    // Each contour is a closed polygon of the same plane: the first one is the
    // outline, and the others are its holes
    ArrayList<ArrayList<Vector3Dd> > contours;
    Vector3Dd normal;
    int slot;
    int order;

  public:
    // Only used by the elements of a list
    SolidSurfaceClaim(): slot(0), order(0) {}
    /**
    @param outline counterclockwise, seen from the side where the surface looks
    @param slot number of the surface for the caller, from 0
    @param order among the claims over the same place, the lowest one wins
    */
    SolidSurfaceClaim(const ArrayList<Vector3Dd> &outline, int slot, int order);

    /**
    @param hole in any sense, in the plane of the outline
    */
    void addHole(const ArrayList<Vector3Dd> &hole) { contours.add(hole); }
    const ArrayList<ArrayList<Vector3Dd> > &getContours() const { return contours; }
    const Vector3Dd &getNormal() const { return normal; }
    int getSlot() const { return slot; }
    int getOrder() const { return order; }
};

#endif
