#ifndef __SKETCHPAD_TRANSFORM_3_D__
#define __SKETCHPAD_TRANSFORM_3_D__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class SketchpadEntity;

/**
Similarity of the space, from the seven numbers of a 3D instance:
translation, rotation vector (axis times angle) and logarithm of the scale.
*/
class SketchpadTransform3D {
  private:
    double linearPart[9];
    double translation[3];

  public:
    /** Identity */
    SketchpadTransform3D();
    explicit SketchpadTransform3D(const SketchpadEntity &instance);
    Vector3Dd transform(double x, double y, double z) const;
    /** @return the transformation that applies `inner` and then this one */
    SketchpadTransform3D compose(const SketchpadTransform3D &inner) const;
};

#endif
