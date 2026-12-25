#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/render/shaders/ConstantShader.h"
#include "vsdk/toolkit/render/shaders/ConstantTextureShader.h"
#include "vsdk/toolkit/render/shaders/CookTorranceShader.h"
#include "vsdk/toolkit/render/shaders/FlatShader.h"
#include "vsdk/toolkit/render/shaders/FlatTexturedShader.h"
#include "vsdk/toolkit/render/shaders/GouraudTextureShader.h"
#include "vsdk/toolkit/render/shaders/PhongBumpShader.h"
#include "vsdk/toolkit/render/shaders/PhongShader.h"
#include "vsdk/toolkit/render/shaders/PhongTextureBumpShader.h"
#include "vsdk/toolkit/render/shaders/PhongTextureShader.h"
#include "vsdk/toolkit/render/shaders/ShaderSelector.h"
Shader* ShaderSelector::select(const RendererConfiguration* qualitySelectionRef)
{
    int shadingType = qualitySelectionRef->getShadingType();
    BOOLEAN textureEnabled = qualitySelectionRef->isTextureSet();
    BOOLEAN bumpMapEnabled = qualitySelectionRef->isBumpMapSet();

    if ( shadingType == RendererConfiguration::SHADING_TYPE_NOLIGHT ) {
        if ( textureEnabled ) return new ConstantTextureShader();
        return new ConstantShader();
    }
    IndirectIlluminationComposition indirect = IndirectIlluminationSelector::select(qualitySelectionRef);
    if ( shadingType == RendererConfiguration::SHADING_TYPE_FLAT ) {
        if ( textureEnabled ) return new FlatTexturedShader(indirect);
        return new FlatShader(indirect);
    }
    if ( shadingType == RendererConfiguration::SHADING_TYPE_GOURAUD ) {
        return new GouraudTextureShader(textureEnabled, indirect);
    }
    if ( shadingType == RendererConfiguration::SHADING_TYPE_PHONG ) {
        if ( bumpMapEnabled ) {
            if ( textureEnabled ) return new PhongTextureBumpShader(indirect);
            return new PhongBumpShader(indirect);
        }
        if ( textureEnabled ) return new PhongTextureShader(indirect);
        return new PhongShader(indirect);
    }
    if ( shadingType == RendererConfiguration::SHADING_TYPE_COOK_TERRANCE ) {
        return new CookTorranceShader(textureEnabled, bumpMapEnabled, indirect);
    }
    return new GouraudTextureShader(textureEnabled, indirect);
}
