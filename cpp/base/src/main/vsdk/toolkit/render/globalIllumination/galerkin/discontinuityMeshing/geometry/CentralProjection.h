#ifndef __CENTRAL_PROJECTION__
#define __CENTRAL_PROJECTION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
The central projection of a point onto a plane, for the discontinuity location
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
class CentralProjection {
  public:
    /**
    The point where the line from center through point meets the plane;
    center must be farther from the plane than point, on the same side
    */
    static Vector3Dd project(
        const Vector3Dd &center,
        const Vector3Dd &point,
        const Vector3Dd &normal,
        double constant);
};

#endif
