package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: gouraudTexturePixelShader.glsl
public final class GouraudTextureShader extends LightingShader {
    public GouraudTextureShader(boolean textureEnabled)
    {
        super(true, textureEnabled, false);
    }

    public GouraudTextureShader(
        boolean textureEnabled,
        IndirectIlluminationComposition indirectIllumination)
    {
        super(true, textureEnabled, false, indirectIllumination);
    }
}
