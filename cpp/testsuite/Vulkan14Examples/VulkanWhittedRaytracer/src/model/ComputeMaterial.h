#ifndef __COMPUTE_MATERIAL__
#define __COMPUTE_MATERIAL__

#include <cstdint>

#include "model/WaveFrontMaterial.h"

/**
`WaveFrontMaterial` in the GLSL `std430` layout of the gpu-compute backend
(96 bytes: each `vec3` aligned to 16 bytes, the scalars packed after
`emission`). The rtx backend reads the same struct with the `scalar` layout
from `WaveFrontMaterial` itself.
*/
class ComputeMaterial {
  public:
    float ambient[3];
    float pad0;
    float diffuse[3];
    float pad1;
    float specular[3];
    float pad2;
    float transmittance[3];
    float pad3;
    float emission[3];
    float shininess;
    float ior;
    float dissolve;
    int32_t illum;
    int32_t textureId;

    static ComputeMaterial
    fromWaveFront(const WaveFrontMaterial &m)
    {
        ComputeMaterial out;
        copy(m.ambient, out.ambient);
        copy(m.diffuse, out.diffuse);
        copy(m.specular, out.specular);
        copy(m.transmittance, out.transmittance);
        copy(m.emission, out.emission);
        out.pad0 = out.pad1 = out.pad2 = out.pad3 = 0.0f;
        out.shininess = m.shininess;
        out.ior = m.ior;
        out.dissolve = m.dissolve;
        out.illum = m.illum;
        out.textureId = m.textureId;
        return out;
    }

  private:
    static void
    copy(const Vector3Df &v, float *out)
    {
        out[0] = v.x();
        out[1] = v.y();
        out[2] = v.z();
    }
};

#endif
