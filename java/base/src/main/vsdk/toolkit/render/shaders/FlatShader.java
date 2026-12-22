package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: flatPixelShader.glsl
public final class FlatShader extends LightingShader {
    public FlatShader()
    {
        super(true, false, false);
    }

    public FlatShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, false, false, indirectIllumination);
    }
}
