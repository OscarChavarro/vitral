#ifndef __LIGHTING_SHADER__
#define __LIGHTING_SHADER__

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
    bool specularEnabled;
    bool textureEnabled;
    bool bumpMapEnabled;
    IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    bool directDiffuseEnabled;

public:
    LightingShader(bool specularEnabled, bool textureEnabled, bool bumpMapEnabled);
    LightingShader(bool specularEnabled, bool textureEnabled, bool bumpMapEnabled,
        const IndirectIlluminationComposition& indirectIllumination);
    virtual ~LightingShader() {}

    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    virtual LocalShadingResult shadeLocal(
        RayHit* infoRef,
        double viewX,
        double viewY,
        double viewZ,
        java::ArrayList<Light*>& lights,
        const PreparedSimpleScene& scene,
        const SurfaceAppearance& surface,
        TraceWorkspace* workspaceRef) override;
};

#endif
