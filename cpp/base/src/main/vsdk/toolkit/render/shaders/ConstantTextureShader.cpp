#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/render/shaders/ConstantTextureShader.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
Shader::LocalShadingResult ConstantTextureShader::shadeLocal(RayHit* info,double,double,double,java::ArrayList<Light*>&,const PreparedSimpleScene&,const SurfaceAppearance& surface,TraceWorkspace*)
{
    SimpleMaterial* material = surface.getMaterial();
    ColorRgb diffuse = material->getDiffuseReference();
    double r=diffuse.r(),g=diffuse.g(),b=diffuse.b();
    if ( surface.getTexture() != 0 ) {
        ColorRgb tc = CpuTextureSamplingConfig::sample(surface.getTexture(), info->getU(), 1-info->getV());
        r*=tc.r(); g*=tc.g(); b*=tc.b();
    }
    return LocalShadingResult(info->getNormal(), ColorRgb(r,g,b));
}
