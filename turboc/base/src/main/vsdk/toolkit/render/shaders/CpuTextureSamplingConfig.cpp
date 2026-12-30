#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
double CpuTextureSamplingConfig::textureOffsetUTexels = -0.5;
double CpuTextureSamplingConfig::textureOffsetVTexels = -0.5;
const double CpuTextureSamplingConfig::NORMAL_OFFSET_U_TEXELS = -0.5;
const double CpuTextureSamplingConfig::NORMAL_OFFSET_V_TEXELS = -0.5;

void CpuTextureSamplingConfig::setTextureOffsetTexels(double uTexels, double vTexels)
{
    textureOffsetUTexels = uTexels;
    textureOffsetVTexels = vTexels;
}

ColorRgb CpuTextureSamplingConfig::sample(Image* textureRef, double u, double v)
{
    if ( textureRef == 0 ) return ColorRgb();
    double du = textureRef->getXSize() > 0 ? textureOffsetUTexels / ((double)textureRef->getXSize()) : 0.0;
    double dv = textureRef->getYSize() > 0 ? textureOffsetVTexels / ((double)textureRef->getYSize()) : 0.0;
    /// OWN: deleted in this function.
    ColorRgb* c = textureRef->getColorRgbBiLinear(u + du, v + dv);
    ColorRgb out;
    if ( c != 0 ) out = *c;
    delete c;
    return out;
}

Vector3Dd CpuTextureSamplingConfig::sampleNormal(NormalMap* normalMapRef, double u, double v)
{
    if ( normalMapRef == 0 ) return Vector3Dd();
    double du = normalMapRef->getXSize() > 0 ? NORMAL_OFFSET_U_TEXELS / ((double)normalMapRef->getXSize()) : 0.0;
    double dv = normalMapRef->getYSize() > 0 ? NORMAL_OFFSET_V_TEXELS / ((double)normalMapRef->getYSize()) : 0.0;
    /// OWN: deleted in this function.
    Vector3Dd* n = normalMapRef->getNormalBiLinear(u + du, v + dv);
    Vector3Dd out;
    if ( n != 0 ) out = *n;
    delete n;
    return out;
}
