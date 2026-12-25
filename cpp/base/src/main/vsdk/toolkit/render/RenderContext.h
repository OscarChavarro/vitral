#ifndef __RENDER_CONTEXT__
#define __RENDER_CONTEXT__

class Shader;

class RenderContext {
private:
    bool localLightingEnabled;
    bool textureEnabled;
    bool bumpMappingEnabled;
    /// BORROW: shader of the render pass; deleted at the end of `SimpleRaytracer::execute`; never
    /// deleted here.
    Shader* localShaderRef;

public:

    /// BORROW: `localShaderRef`: kept in attribute `localShaderRef` (see its owner); never deleted
    /// here.
    RenderContext(
        bool localLightingEnabled,
        bool textureEnabled,
        bool bumpMappingEnabled,
        Shader* localShaderRef)
        : localLightingEnabled(localLightingEnabled),
          textureEnabled(textureEnabled),
          bumpMappingEnabled(bumpMappingEnabled),
          localShaderRef(localShaderRef)
    {
    }

    bool isLocalLightingEnabled() const { return localLightingEnabled; }
    bool isTextureEnabled() const { return textureEnabled; }
    bool isBumpMappingEnabled() const { return bumpMappingEnabled; }
    /// BORROW (return): shader of the render pass; only `SimpleRaytracer::execute` deletes it, at
    /// the end of the pass.
    Shader *getLocalShader() const { return localShaderRef; }
};

#endif
