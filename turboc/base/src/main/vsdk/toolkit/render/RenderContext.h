#ifndef __RENDER_CONTEXT__
#define __RENDER_CONTEXT__

#include "vsdk/toolkit/common/VSDK.h"

class Shader;

class RenderContext {
private:
    BOOLEAN localLightingEnabled;
    BOOLEAN textureEnabled;
    BOOLEAN bumpMappingEnabled;
    Shader* localShader;

public:
    RenderContext(
        BOOLEAN localLightingEnabled,
        BOOLEAN textureEnabled,
        BOOLEAN bumpMappingEnabled,
        Shader* localShader)
        : localLightingEnabled(localLightingEnabled),
          textureEnabled(textureEnabled),
          bumpMappingEnabled(bumpMappingEnabled),
          localShader(localShader)
    {
    }

    BOOLEAN isLocalLightingEnabled() const { return localLightingEnabled; }
    BOOLEAN isTextureEnabled() const { return textureEnabled; }
    BOOLEAN isBumpMappingEnabled() const { return bumpMappingEnabled; }
    Shader *getLocalShader() const { return localShader; }
};

#endif
