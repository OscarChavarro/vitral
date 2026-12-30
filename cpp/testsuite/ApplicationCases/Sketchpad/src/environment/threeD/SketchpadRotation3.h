#ifndef __SKETCHPAD_ROTATION_3__
#define __SKETCHPAD_ROTATION_3__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Rotation vectors: axis times angle in radians, as in the 3D instances.
*/
class SketchpadRotation3 {
  public:
    /** @return the rotation that applies `inner` and then `outer`, with an angle of half a turn at most */
    static Vector3Dd compose(const Vector3Dd &outer, const Vector3Dd &inner);
};

#endif
