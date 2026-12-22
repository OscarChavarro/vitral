#ifndef __FLAT_SHADER__
#define __FLAT_SHADER__
#include "vsdk/toolkit/render/shaders/LightingShader.h"
class FlatShader : public LightingShader {
public:
    FlatShader() : LightingShader(true, false, false) {}
    explicit FlatShader(const IndirectIlluminationComposition& indirectIllumination) :
        LightingShader(true, false, false, indirectIllumination) {}
};
#endif
