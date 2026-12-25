package vsdk.toolkit.render.shaders;

import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

public final class ShaderSelector {
    private ShaderSelector()
    {
    }

    /// BORROW: `qualitySelectionRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static Shader select(RendererConfiguration qualitySelectionRef)
    {
        int shadingType = qualitySelectionRef.getShadingType();
        boolean textureEnabled = qualitySelectionRef.isTextureSet();
        boolean bumpMapEnabled = qualitySelectionRef.isBumpMapSet();

        if ( shadingType == RendererConfiguration.SHADING_TYPE_NOLIGHT ) {
            if ( textureEnabled ) {
                return new ConstantTextureShader();
            }
            return new ConstantShader();
        }

        IndirectIlluminationComposition indirect = IndirectIlluminationSelector.select(qualitySelectionRef);
        if ( shadingType == RendererConfiguration.SHADING_TYPE_FLAT ) {
            if ( textureEnabled ) {
                return new FlatTexturedShader(indirect);
            }
            return new FlatShader(indirect);
        }

        if ( shadingType == RendererConfiguration.SHADING_TYPE_GOURAUD ) {
            return new GouraudTextureShader(textureEnabled, indirect);
        }

        if ( shadingType == RendererConfiguration.SHADING_TYPE_PHONG ) {
            if ( bumpMapEnabled ) {
                if ( textureEnabled ) {
                    return new PhongTextureBumpShader(indirect);
                }
                return new PhongBumpShader(indirect);
            }
            if ( textureEnabled ) {
                return new PhongTextureShader(indirect);
            }
            return new PhongShader(indirect);
        }

        if ( shadingType == RendererConfiguration.SHADING_TYPE_COOK_TERRANCE ) {
            return new CookTorranceShader(textureEnabled, bumpMapEnabled, indirect);
        }

        return new GouraudTextureShader(textureEnabled, indirect);
    }
}
