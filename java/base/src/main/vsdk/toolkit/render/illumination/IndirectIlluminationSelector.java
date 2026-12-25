package vsdk.toolkit.render.illumination;

import vsdk.toolkit.environment.material.IndirectIlluminationModel;
import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
Builds the providers of the indirect illumination schemes that a
`RendererConfiguration` sets, as `ShaderSelector` builds its shader.
*/
public final class IndirectIlluminationSelector {
    private IndirectIlluminationSelector()
    {
    }

    /**
    @param configurationRef the configuration, or null
    @return one provider per scheme set in `configurationRef`, in the order of
    `IndirectIlluminationModel`; a `NoIndirectIlluminationProvider` when no
    scheme is set; the constant ambient term when `configurationRef` is null
    */
    /// BORROW: `configurationRef`: valid during the call.
    public static IndirectIlluminationComposition select(RendererConfiguration configurationRef)
    {
        if ( configurationRef == null ) {
            return select(IndirectIlluminationModelUtil.DEFAULT_MODELS);
        }
        return select(configurationRef.getIndirectIlluminationModels());
    }

    /**
    @param models bits of the schemes (see `IndirectIlluminationModelUtil.bit`)
    @return the composition of the bits of `models`
    */
    public static IndirectIlluminationComposition select(int models)
    {
        IndirectIlluminationComposition composition = new IndirectIlluminationComposition();
        for ( int i = 0; i < IndirectIlluminationModelUtil.COUNT; i++ ) {
            IndirectIlluminationModel model = IndirectIlluminationModelUtil.fromCode(i);
            if ( (models & IndirectIlluminationModelUtil.bit(model)) == 0 ) {
                continue;
            }
            switch ( model ) {
              case CONSTANT_AMBIENT:
                composition.add(new ConstantAmbientProvider());
                break;
            }
        }
        if ( composition.size() == 0 ) {
            composition.add(new NoIndirectIlluminationProvider());
        }
        return composition;
    }
}
