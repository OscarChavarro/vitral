#ifndef __GLOBAL_UNIFORMS__
#define __GLOBAL_UNIFORMS__

#include "java/util/ArrayList.h"

/**
Camera matrices built by `GlobalUniformsBuilder` (column major, 16 floats
each). The ray tracers read `viewInverse` and `projInverse` from
`PushConstantRay` (see `PushConstantRay::setCamera`); `viewProj` is kept for
raster passes. Without a camera all three stay identity.
*/
class GlobalUniforms {
  public:
    static constexpr long int MatrixElements = 16;

    GlobalUniforms()
        : viewProj(MatrixElements), viewInverse(MatrixElements), projInverse(MatrixElements)
    {
        addIdentity(viewProj);
        addIdentity(viewInverse);
        addIdentity(projInverse);
    }

    java::ArrayList<float> viewProj;
    java::ArrayList<float> viewInverse;
    java::ArrayList<float> projInverse;

  private:
    static void addIdentity(java::ArrayList<float> &m)
    {
        for (long int i = 0; i < MatrixElements; i++) {
            m.add(i % 5 == 0 ? 1.0f : 0.0f);
        }
    }
};

#endif
