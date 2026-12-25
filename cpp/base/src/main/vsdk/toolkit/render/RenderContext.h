#ifndef __RENDER_CONTEXT__
#define __RENDER_CONTEXT__

class Shader;

class RenderContext {
private:
    bool localLightingEnabled;
    bool textureEnabled;
    bool bumpMappingEnabled;
    Shader* localShader;

public:

    RenderContext(
        bool localLightingEnabled,
        bool textureEnabled,
        bool bumpMappingEnabled,
        Shader* localShader)
        : localLightingEnabled(localLightingEnabled),
          textureEnabled(textureEnabled),
          bumpMappingEnabled(bumpMappingEnabled),
          localShader(localShader)
    {
    }

    bool isLocalLightingEnabled() const { return localLightingEnabled; }
    bool isTextureEnabled() const { return textureEnabled; }
    bool isBumpMappingEnabled() const { return bumpMappingEnabled; }
    Shader *getLocalShader() const { return localShader; }
};

#endif
