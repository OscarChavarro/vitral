#ifndef __LIGHTING_SHADER__
#define __LIGHTING_SHADER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/shaders/Shader.h"

/**
Heuristic Whitted model [WHIT1980] over the direct lights of the scene
(diffuse and, optionally, specular, with shadow rays), plus the indirect
illumination of an `IndirectIlluminationComposition` (by default, the
constant ambient term).
*/
class LightingShader : public Shader {
private:
    BOOLEAN specularEnabled;
    BOOLEAN textureEnabled;
    BOOLEAN bumpMapEnabled;
    IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    BOOLEAN directDiffuseEnabled;

public:
    LightingShader(BOOLEAN specularEnabled, BOOLEAN textureEnabled, BOOLEAN bumpMapEnabled);
    LightingShader(BOOLEAN specularEnabled, BOOLEAN textureEnabled, BOOLEAN bumpMapEnabled,
        const IndirectIlluminationComposition& indirectIllumination);
    virtual ~LightingShader() {}

    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    virtual LocalShadingResult shadeLocal(
        RayHit* infoRef,
        double viewX,
        double viewY,
        double viewZ,
        ArrayList<Light*>& lights,
        const PreparedSimpleScene& scene,
        const SurfaceAppearance& surface,
        TraceWorkspace* workspaceRef);
};

#endif
