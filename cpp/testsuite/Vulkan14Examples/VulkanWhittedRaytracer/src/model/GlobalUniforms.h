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
        setIdentity(viewProj);
        setIdentity(viewInverse);
        setIdentity(projInverse);
    }

    java::ArrayList<float> viewProj;
    java::ArrayList<float> viewInverse;
    java::ArrayList<float> projInverse;

  private:
    static void setIdentity(java::ArrayList<float> &m)
    {
        for (long int i = 0; i < MatrixElements; i++) {
            m.set(i, 0.0f);
        }
        m.set(0, 1.0f);
        m.set(5, 1.0f);
        m.set(10, 1.0f);
        m.set(15, 1.0f);
    }
};

#endif
