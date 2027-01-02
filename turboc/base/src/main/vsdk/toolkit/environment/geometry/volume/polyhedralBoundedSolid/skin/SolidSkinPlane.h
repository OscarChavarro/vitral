#ifndef __SOLID_SKIN_PLANE__
#define __SOLID_SKIN_PLANE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
The plane of a face with its own coordinates: seen from the side of the
normal they are counterclockwise. In a vertical plane, the first one is
horizontal.
*/
class SolidSkinPlane {
  private:
    Vector3Dd normal;
    Vector3Dd axisU;
    Vector3Dd axisV;
    Vector3Dd origin;

    static Vector3Dd doubleAreaOf(const ArrayList<Vector3Dd> &polygon);

  public:
    // Only used by the elements of a list
    SolidSkinPlane() {}
    /**
    @param normal of length 1
    */
    SolidSkinPlane(const Vector3Dd &normal, const Vector3Dd &point);

    /**
    @return the unit normal of a polygon that is counterclockwise from its side
    */
    static Vector3Dd normalOf(const ArrayList<Vector3Dd> &polygon);
    /**
    @param loops the contour of a face and the ones of its holes, which turn to
    the other side, in any order
    @return the unit normal of the face
    */
    static Vector3Dd normalOfLoops(const ArrayList<ArrayList<Vector3Dd> > &loops);

    Vector2Dd project(const Vector3Dd &point) const;
    Vector3Dd unproject(const Vector2Dd &point) const;
    /**
    @return how far the point is from the plane, positive at the side of the normal
    */
    double signedDistance(const Vector3Dd &point) const;
    /**
    @return whether a polygon is in this plane and looks to the same side
    */
    BOOLEAN hasPolygon(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &polygonNormal, double tolerance) const;
    const Vector3Dd &getNormal() const { return normal; }
};

#endif
