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

    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        ColorRgb rad;
        if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ||
             galerkinState.isJacobi() ) {
            rad = galerkinElement.getRadiance()[0].toColorRgb();
        }
        else {
            rad = galerkinElement.getUnShotRadiance()[0].toColorRgb();
        }
        accumulatedRadiance = accumulatedRadiance.maximum(rad);
    }
}
