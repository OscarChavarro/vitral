#ifndef __PUSH_CONSTANT_RAY__
#define __PUSH_CONSTANT_RAY__

#include "model/GlobalUniforms.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

/**
Push constants of both ray tracing backends, byte for byte the
`PushConstantRay` of `sceneTypes.glsl`. The camera matrices travel here
instead of a uniform buffer: 192 bytes fit in the 256 bytes of push
constants that Vulkan 1.4 guarantees (`maxPushConstantsSize`).
*/
class PushConstantRay {
  public:
    Vector4Df clearColor{0.0f, 0.0f, 0.0f, 0.0f};
    Vector3Df lightPosition{0.0f, 0.0f, 0.0f};
    float lightIntensity{0.0f};
    int lightType{0};
    int maxBounces{0};
    /** std430 aligns the next vec4 to 16 bytes (offset 48); Vector4Df only
    to 4, so without this padding every later member was 8 bytes early */
    int padding0[2]{0, 0};
    Vector4Df absorptionAndBeer{0.0f, 0.0f, 0.0f, 0.0f};
    /** Column major, as `GlobalUniforms` */
    float viewInverse[16]{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    float projInverse[16]{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    void
    setCamera(const GlobalUniforms &camera)
    {
        for (long int i = 0; i < GlobalUniforms::MatrixElements; i++) {
            viewInverse[i] = camera.viewInverse.get(i);
            projInverse[i] = camera.projInverse.get(i);
        }
    }
};

static_assert(sizeof(PushConstantRay) == 192,
    "PushConstantRay must match sceneTypes.glsl (std430, 192 bytes)");

#endif
