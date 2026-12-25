#ifndef __COOK_TORRANCE_SHADER__
#define __COOK_TORRANCE_SHADER__

#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/shaders/Shader.h"
class CookTorranceShader : public Shader {
private:
    bool textureEnabled;
    bool bumpMapEnabled;
    IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    bool directDiffuseEnabled;
public:
    CookTorranceShader(bool textureEnabled, bool bumpMapEnabled);
    CookTorranceShader(bool textureEnabled, bool bumpMapEnabled,
        const IndirectIlluminationComposition& indirectIllumination);
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    virtual LocalShadingResult shadeLocal(RayHit* infoRef,double viewX,double viewY,double viewZ,java::ArrayList<Light*>& lights,const PreparedSimpleScene& scene,const SurfaceAppearance& surface,TraceWorkspace* workspaceRef) override;
};

#endif
