package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: phongTexturePixelShader.glsl
public final class PhongTextureShader extends LightingShader {
    public PhongTextureShader()
    {
        super(true, true, false);
    }

    public PhongTextureShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, true, false, indirectIllumination);
    }
}
