#ifndef __RENDER_CONTEXT__
#define __RENDER_CONTEXT__

#include "vsdk/toolkit/common/VSDK.h"

class Shader;

class RenderContext {
private:
    BOOLEAN localLightingEnabled;
    BOOLEAN textureEnabled;
    BOOLEAN bumpMappingEnabled;
    /// BORROW: shader of the render pass; deleted at the end of `SimpleRaytracer::execute`; never
    /// deleted here.
    Shader* localShaderRef;

public:
    /// BORROW: `localShaderRef`: kept in attribute `localShaderRef` (see its owner); never deleted
    /// here.
    RenderContext(
        BOOLEAN localLightingEnabled,
        BOOLEAN textureEnabled,
        BOOLEAN bumpMappingEnabled,
        Shader* localShaderRef)
        : localLightingEnabled(localLightingEnabled),
          textureEnabled(textureEnabled),
          bumpMappingEnabled(bumpMappingEnabled),
          localShaderRef(localShaderRef)
    {
    }

    BOOLEAN isLocalLightingEnabled() const { return localLightingEnabled; }
    BOOLEAN isTextureEnabled() const { return textureEnabled; }
    BOOLEAN isBumpMappingEnabled() const { return bumpMappingEnabled; }
    /// BORROW (return): shader of the render pass; only `SimpleRaytracer::execute` deletes it, at
    /// the end of the pass.
    Shader *getLocalShader() const { return localShaderRef; }
};

#endif
