#ifndef __CONSTANT_TEXTURE_SHADER__
#define __CONSTANT_TEXTURE_SHADER__
#include "vsdk/toolkit/render/shaders/Shader.h"
class ConstantTextureShader : public Shader {
public:
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    virtual LocalShadingResult shadeLocal(RayHit* infoRef,double,double,double,java::ArrayList<Light*>&,const PreparedSimpleScene&,const SurfaceAppearance& surface,TraceWorkspace*) override;
};
#endif
