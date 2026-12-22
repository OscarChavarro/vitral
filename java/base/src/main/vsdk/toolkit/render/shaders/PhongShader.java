package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: phongPixelShader.glsl
public final class PhongShader extends LightingShader {
    public PhongShader()
    {
        super(true, false, false);
    }

    public PhongShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, false, false, indirectIllumination);
    }
}
