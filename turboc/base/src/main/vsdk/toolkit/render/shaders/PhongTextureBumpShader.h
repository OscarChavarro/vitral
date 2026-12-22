#ifndef __PHONG_TEXTURE_BUMP_SHADER__
#define __PHONG_TEXTURE_BUMP_SHADER__
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/shaders/LightingShader.h"
class PhongTextureBumpShader : public LightingShader {
public:
    PhongTextureBumpShader() : LightingShader(TRUE, TRUE, TRUE) {}
    explicit PhongTextureBumpShader(const IndirectIlluminationComposition& indirectIllumination) :
        LightingShader(TRUE, TRUE, TRUE, indirectIllumination) {}
};
#endif
