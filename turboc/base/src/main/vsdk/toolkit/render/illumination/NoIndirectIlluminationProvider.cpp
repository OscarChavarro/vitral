#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.h"

ColorRgb NoIndirectIlluminationProvider::evaluateIrradiance(const IndirectIlluminationQuery& query) const
{
    (void)query;
    return ColorRgb(0.0, 0.0, 0.0);
}

IndirectIlluminationReflectance::Value NoIndirectIlluminationProvider::getReflectance() const
{
    return IndirectIlluminationReflectance::AMBIENT_COEFFICIENT;
}

BOOLEAN NoIndirectIlluminationProvider::includesDirectDiffuse() const
{
    return FALSE;
}

const char* NoIndirectIlluminationProvider::getName() const
{
    return "noIndirectIllumination";
}

IndirectIlluminationProvider* NoIndirectIlluminationProvider::copy() const
{
    return new NoIndirectIlluminationProvider(*this);
}
