#ifndef __GLOBAL_UNIFORMS_BUILDER__
#define __GLOBAL_UNIFORMS_BUILDER__

#include "model/GlobalUniforms.h"

class Camera;

/**
Camera matrices of the shaders (`GlobalUniforms`): right handed look-at view
and zero-to-one depth perspective projection, plus their inverses, which
`raytrace.rgen` uses to build the primary rays.
*/
class GlobalUniformsBuilder {
  public:
    static GlobalUniforms fromCamera(const Camera &camera, float aspectRatio);

  private:
    static void identity(float *m);
    static void multiply(const float *a, const float *b, float *c);
    static void lookAtRh(const float *eye, const float *center, const float *up,
        float *m);
    static void perspectiveRhZo(float fovRad, float aspectRatio, float zNear,
        float zFar, float *m);
    static bool invert(const float *m, float *out);
};

#endif
