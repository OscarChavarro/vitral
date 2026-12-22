package vsdk.toolkit.render.shaders;

import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;

// GLSL analogue: flatTexturedPixelShader.glsl
public final class FlatTexturedShader extends LightingShader {
    public FlatTexturedShader()
    {
        super(true, true, false);
    }

    public FlatTexturedShader(IndirectIlluminationComposition indirectIllumination)
    {
        super(true, true, false, indirectIllumination);
    }
}
