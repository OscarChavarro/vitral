#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/render/illumination/ConstantAmbientProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"

ColorRgb ConstantAmbientProvider::evaluateIrradiance(const IndirectIlluminationQuery& query) const
{
    const ArrayList<Light*>& lights = query.getLights();
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    for ( long int i = 0; i < lights.size(); i++ ) {
        /// BORROW: element of `lights`; valid in this function; never deleted here.
        const Light* lightRef = lights.get(i);
        if ( lightRef == 0 || !lightRef->isAmbient() ) {
            continue;
        }
        const ColorRgb& emission = lightRef->getEmission();
        r += emission.r();
        g += emission.g();
        b += emission.b();
    }
    return ColorRgb(r, g, b);
}

IndirectIlluminationReflectance::Value ConstantAmbientProvider::getReflectance() const
{
    return IndirectIlluminationReflectance::AMBIENT_COEFFICIENT;
}

BOOLEAN ConstantAmbientProvider::includesDirectDiffuse() const
{
    return FALSE;
}

const char* ConstantAmbientProvider::getName() const
{
    return "constantAmbient";
}

IndirectIlluminationProvider* ConstantAmbientProvider::copy() const
{
    return new ConstantAmbientProvider(*this);
}
