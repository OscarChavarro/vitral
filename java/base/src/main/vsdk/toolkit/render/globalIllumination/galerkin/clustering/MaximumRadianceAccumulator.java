package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

public final class MaximumRadianceAccumulator implements ClusterLeafOperation {
    private ColorRgb accumulatedRadiance;

    public MaximumRadianceAccumulator() {
        accumulatedRadiance = new ColorRgb();
        accumulatedRadiance = new ColorRgb(0.0, 0.0, 0.0);
    }

    public ColorRgb getAccumulatedRadiance() {
        return accumulatedRadiance;
    }

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    @Override
    public void apply(
        GalerkinElement galerkinElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        ColorRgb rad;
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ||
             galerkinStateRef.isJacobi() ) {
            rad = galerkinElementRef.getRadiance()[0].toColorRgb();
        }
        else {
            rad = galerkinElementRef.getUnShotRadiance()[0].toColorRgb();
        }
        accumulatedRadiance = accumulatedRadiance.maximum(rad);
    }
}
