import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";

export interface ClusterLeafOperation {
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call
    apply(galerkinElementRef: GalerkinElement, galerkinStateRef: GalerkinState, epsilon: number): void;
}
