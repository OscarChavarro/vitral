#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/render/shaders/ConstantTextureShader.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
Shader::LocalShadingResult ConstantTextureShader::shadeLocal(RayHit* infoRef,double,double,double,java::ArrayList<Light*>&,const PreparedSimpleScene&,const SurfaceAppearance& surface,TraceWorkspace*)
{
    /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never deleted
    /// here.
    SimpleMaterial* materialRef = surface.getMaterial();
    ColorRgb diffuse = materialRef->getDiffuseReference();
    double r=diffuse.r(),g=diffuse.g(),b=diffuse.b();
    if ( surface.getTexture() != 0 ) {
        ColorRgb tc = CpuTextureSamplingConfig::sample(surface.getTexture(), infoRef->getU(), 1-infoRef->getV());
        r*=tc.r(); g*=tc.g(); b*=tc.b();
    }
    return LocalShadingResult(infoRef->getNormal(), ColorRgb(r,g,b));
}
