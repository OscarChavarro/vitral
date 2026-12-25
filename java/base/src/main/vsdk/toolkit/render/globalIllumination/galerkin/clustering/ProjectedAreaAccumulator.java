package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

public final class ProjectedAreaAccumulator implements ClusterLeafOperation {
    private double totalProjectedArea;

    public ProjectedAreaAccumulator() {
        totalProjectedArea = 0.0;
    }

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    @Override
    public void apply(
        GalerkinElement galerkinElementRef,
        GalerkinState galerkinStateRef,
        double epsilon) {
        totalProjectedArea += ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElementRef, epsilon);
    }

    public double getTotalProjectedArea() {
        return totalProjectedArea;
    }
}
