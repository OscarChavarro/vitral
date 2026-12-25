#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"

/**
@return the coefficient of the material of `query` that `reflectance` names
*/
static ColorRgb reflectanceOf(IndirectIlluminationReflectance::Value reflectance,
    const IndirectIlluminationQuery& query)
{
    /// BORROW: result of `IndirectIlluminationQuery::getMaterial`; valid in this function; never
    /// deleted here.
    const SimpleMaterial* materialRef = query.getMaterial();
    if ( materialRef == 0 ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    if ( reflectance == IndirectIlluminationReflectance::AMBIENT_COEFFICIENT ) {
        return materialRef->getAmbientReference();
    }
    ColorRgb diffuse = materialRef->getDiffuseReference();
    /// BORROW: result of `IndirectIlluminationQuery::getHit`; valid in this function; never deleted
    /// here.
    const RayHit* hitRef = query.getHit();
    if ( hitRef != 0 && query.getTexture() != 0 ) {
        // The same texel the direct diffuse term of the shaders reads
        diffuse = diffuse.multiply(CpuTextureSamplingConfig::sample(query.getTexture(), hitRef->getU(), 1 - hitRef->getV()));
    }
    return diffuse;
}

IndirectIlluminationComposition::IndirectIlluminationComposition()
{
}

IndirectIlluminationComposition::IndirectIlluminationComposition(const IndirectIlluminationComposition& other)
{
    copyProvidersFrom(other);
}

IndirectIlluminationComposition& IndirectIlluminationComposition::operator=(
    const IndirectIlluminationComposition& other)
{
    if ( this != &other ) {
        deleteProviders();
        copyProvidersFrom(other);
    }
    return *this;
}

IndirectIlluminationComposition::~IndirectIlluminationComposition()
{
    deleteProviders();
}

void IndirectIlluminationComposition::copyProvidersFrom(const IndirectIlluminationComposition& other)
{
    for ( long int i = 0; i < other.providers.size(); i++ ) {
        // Through add: Turbo C++'s `new` gives NULL when memory runs out
        add(other.providers.get(i)->copy());
    }
}

void IndirectIlluminationComposition::deleteProviders()
{
    for ( long int i = 0; i < providers.size(); i++ ) {
        delete providers.get(i);
    }
    providers.clear();
}

void IndirectIlluminationComposition::add(IndirectIlluminationProvider* provider)
{
    if ( provider != 0 ) {
        providers.add(provider);
    }
}

long int IndirectIlluminationComposition::size() const
{
    return providers.size();
}

const IndirectIlluminationProvider* IndirectIlluminationComposition::get(long int index) const
{
    return providers.get(index);
}

BOOLEAN IndirectIlluminationComposition::includesDirectDiffuse() const
{
    for ( long int i = 0; i < providers.size(); i++ ) {
        if ( providers.get(i)->includesDirectDiffuse() ) {
            return TRUE;
        }
    }
    return FALSE;
}

ColorRgb IndirectIlluminationComposition::evaluateContribution(const IndirectIlluminationQuery& query) const
{
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    for ( long int i = 0; i < providers.size(); i++ ) {
        /// BORROW: element of `providers`; valid in this function; never deleted here.
        const IndirectIlluminationProvider* providerRef = providers.get(i);
        ColorRgb irradiance = providerRef->evaluateIrradiance(query);
        ColorRgb reflectance = reflectanceOf(providerRef->getReflectance(), query);
        r += reflectance.r() * irradiance.r();
        g += reflectance.g() * irradiance.g();
        b += reflectance.b() * irradiance.b();
    }
    return ColorRgb(r, g, b);
}
