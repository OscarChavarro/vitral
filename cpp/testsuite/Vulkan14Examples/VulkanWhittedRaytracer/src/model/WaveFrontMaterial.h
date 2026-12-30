#ifndef __WAVE_FRONT_MATERIAL__
#define __WAVE_FRONT_MATERIAL__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

class WaveFrontMaterial {
  public:
    static constexpr int LAYERS_MASK = 0x07;

    Vector3Df ambient{0.0f, 0.0f, 0.0f};
    Vector3Df diffuse{0.0f, 0.0f, 0.0f};
    Vector3Df specular{0.0f, 0.0f, 0.0f};
    Vector3Df transmittance{0.0f, 0.0f, 0.0f};
    Vector3Df emission{0.0f, 0.0f, 0.0f};
    float shininess{0.0f};
    float ior{1.0f};
    float dissolve{1.0f};
    int illum{LAYERS_MASK};
    int textureId{-1};
};

#endif
