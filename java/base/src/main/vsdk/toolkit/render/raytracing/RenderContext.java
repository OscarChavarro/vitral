package vsdk.toolkit.render.raytracing;
import vsdk.toolkit.render.shaders.Shader;

final class RenderContext {
    private final boolean localLightingEnabled;
    private final boolean textureEnabled;
    private final boolean bumpMappingEnabled;
    private final Shader localShader;

    RenderContext(
        boolean localLightingEnabled,
        boolean textureEnabled,
        boolean bumpMappingEnabled,
        Shader localShader)
    {
        this.localLightingEnabled = localLightingEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMappingEnabled = bumpMappingEnabled;
        this.localShader = localShader;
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

    public Shader getLocalShader() {
        return localShader;
    }
}
