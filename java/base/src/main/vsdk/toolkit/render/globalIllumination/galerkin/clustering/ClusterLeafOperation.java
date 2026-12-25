package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

public interface ClusterLeafOperation {
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    void apply(GalerkinElement galerkinElementRef, GalerkinState galerkinStateRef, double epsilon);
}
