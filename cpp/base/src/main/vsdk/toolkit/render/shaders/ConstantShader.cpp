#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/render/shaders/ConstantShader.h"
Shader::LocalShadingResult ConstantShader::shadeLocal(RayHit* info,double,double,double,java::ArrayList<Light*>&,const PreparedSimpleScene&,const SurfaceAppearance& surface,TraceWorkspace*)
{ return LocalShadingResult(info->getNormal(), ColorRgb(surface.getMaterial()->getDiffuseReference())); }
