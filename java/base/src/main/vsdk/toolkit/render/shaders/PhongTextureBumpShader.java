package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: phongTextureBumpPixelShader.glsl
public final class PhongTextureBumpShader extends LightingShader {
    public PhongTextureBumpShader()
    {
        super(true, true, true);
    }

    public PhongTextureBumpShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, true, true, indirectIllumination);
    }
}
