package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: phongTextureBumpPixelShader.glsl with texture disabled
public final class PhongBumpShader extends LightingShader {
    public PhongBumpShader()
    {
        super(true, false, true);
    }

    public PhongBumpShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, false, true, indirectIllumination);
    }
}
