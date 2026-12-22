#ifndef __PHONG_BUMP_SHADER__
#define __PHONG_BUMP_SHADER__
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/shaders/LightingShader.h"
class PhongBumpShader : public LightingShader {
public:
    PhongBumpShader() : LightingShader(TRUE, FALSE, TRUE) {}
    explicit PhongBumpShader(const IndirectIlluminationComposition& indirectIllumination) :
        LightingShader(TRUE, FALSE, TRUE, indirectIllumination) {}
};
#endif
