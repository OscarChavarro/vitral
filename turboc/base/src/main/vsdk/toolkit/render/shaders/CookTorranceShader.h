#ifndef __COOK_TORRANCE_SHADER__
#define __COOK_TORRANCE_SHADER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/shaders/Shader.h"
class CookTorranceShader : public Shader {
private:
    BOOLEAN textureEnabled;
    BOOLEAN bumpMapEnabled;
    IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    BOOLEAN directDiffuseEnabled;
public:
    CookTorranceShader(BOOLEAN textureEnabled, BOOLEAN bumpMapEnabled);
    CookTorranceShader(BOOLEAN textureEnabled, BOOLEAN bumpMapEnabled,
        const IndirectIlluminationComposition& indirectIllumination);
    virtual LocalShadingResult shadeLocal(RayHit* info,double viewX,double viewY,double viewZ,ArrayList<Light*>& lights,const PreparedSimpleScene& scene,const SurfaceAppearance& surface,TraceWorkspace* workspace);
};

#endif
