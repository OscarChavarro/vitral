#ifndef __CONSTANT_SHADER__
#define __CONSTANT_SHADER__
#include "vsdk/toolkit/render/shaders/Shader.h"
class ConstantShader : public Shader {
public:
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    virtual LocalShadingResult shadeLocal(RayHit* infoRef,double,double,double,ArrayList<Light*>&,const PreparedSimpleScene&,const SurfaceAppearance& surface,TraceWorkspace*);
};
#endif
