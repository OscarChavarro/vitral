package vsdk.toolkit.render.raytracing;
import vsdk.toolkit.render.shaders.Shader;

final class RenderContext {
    private final boolean localLightingEnabled;
    private final boolean textureEnabled;
    private final boolean bumpMappingEnabled;
    /// BORROW: shader of the render pass; released at the end of `SimpleRaytracer.execute`.
    private final Shader localShaderRef;

    /// BORROW: `localShaderRef`: kept in attribute `localShaderRef` (see its owner).
    RenderContext(
        boolean localLightingEnabled,
        boolean textureEnabled,
        boolean bumpMappingEnabled,
        Shader localShaderRef)
    {
        this.localLightingEnabled = localLightingEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMappingEnabled = bumpMappingEnabled;
        this.localShaderRef = localShaderRef;
    }

    public boolean isLocalLightingEnabled() {
        return localLightingEnabled;
    }

    public boolean isTextureEnabled() {
        return textureEnabled;
    }

    public boolean isBumpMappingEnabled() {
        return bumpMappingEnabled;
    }

    /// BORROW (return): shader of the render pass; only `SimpleRaytracer.execute` releases it, at
    /// the end of the pass.
    public Shader getLocalShader() {
        return localShaderRef;
    }
}
