#ifndef __SKETCHPAD_PLACE_3__
#define __SKETCHPAD_PLACE_3__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A place of the space where a point is wanted: coordinates for a new one, or a
point that exists.
*/
class SketchpadPlace3 {
  private:
    Vector3Dd position;
    int pointId;

  public:
    SketchpadPlace3() : pointId(0) {}
    explicit SketchpadPlace3(const Vector3Dd &inPosition) : position(inPosition), pointId(0) {}
    /** Over a point that exists */
    explicit SketchpadPlace3(int inPointId) : pointId(inPointId) {}

    const Vector3Dd &getPosition() const { return position; }
    /** @return the point that is there, or 0 */
    int getPointId() const { return pointId; }
};

#endif
