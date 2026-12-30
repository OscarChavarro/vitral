package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

public final class PowerAccumulator implements ClusterLeafOperation {
    private ColorRgb sourceRadiance;
    private Vector3Dd samplePoint;
    private ColorRgb accumulatedRadiance;

    public PowerAccumulator(ColorRgb inSourceRadiance, Vector3Dd inSamplePoint) {
        sourceRadiance = inSourceRadiance;
        samplePoint = inSamplePoint;
        accumulatedRadiance = new ColorRgb();
        accumulatedRadiance = new ColorRgb(0.0, 0.0, 0.0);
    }

    public ColorRgb getAccumulatedRadiance() {
        return accumulatedRadiance;
    }

    /**
Accumulates this leaf contribution towards the sample point of the operation.
The contribution is weighted by projected area (cosine term and patch area),
uses the radiance channel that matches the current Galerkin iteration mode,
and ignores intra-cluster visibility.
*/
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    @Override
    public void apply(
        GalerkinElement galerkinElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        Vector3Dd dir = new Vector3Dd();
        dir = samplePoint.subtract(galerkinElementRef.getFace().getMidPoint());
        double dist = dir.length();
        double srcOs;
        if ( dist < epsilon ) {
            srcOs = 1.0;
        }
        else {
            srcOs = dir.dotProduct(galerkinElementRef.getFace().getNormal()) / dist;
        }
        if ( srcOs <= 0.0 ) {
            return;
        }

        ColorRgb rad;
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ||
             galerkinStateRef.isJacobi() ) {
            rad = galerkinElementRef.getRadiance()[0].toColorRgb();
        }
        else {
            rad = galerkinElementRef.getUnShotRadiance()[0].toColorRgb();
        }

        accumulatedRadiance = sourceRadiance.addScaled(srcOs * galerkinElementRef.getArea(), rad);
    }
}
