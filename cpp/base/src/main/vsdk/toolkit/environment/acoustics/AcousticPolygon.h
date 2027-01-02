#ifndef __ACOUSTIC_POLYGON__
#define __ACOUSTIC_POLYGON__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A convex polygon that the sound finds.
Immutable.
*/
class AcousticPolygon final {
  private:
    java::ArrayList<Vector3Dd> corners;
    java::String material;

  public:
    // Only used by ArrayList
    AcousticPolygon() {}
    /**
    @param corners counterclockwise from the air, in meters
    @param material its name for the sound
    */
    AcousticPolygon(const java::ArrayList<Vector3Dd> &corners, const java::String &material):
        corners(corners), material(material) {}

    const java::ArrayList<Vector3Dd> &getCorners() const { return corners; }
    const java::String &getMaterial() const { return material; }
};

#endif
