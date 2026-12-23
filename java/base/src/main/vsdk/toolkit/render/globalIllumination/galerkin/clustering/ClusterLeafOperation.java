package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

public interface ClusterLeafOperation {
    void apply(GalerkinElement galerkinElement, GalerkinState galerkinState, double epsilon);
}
