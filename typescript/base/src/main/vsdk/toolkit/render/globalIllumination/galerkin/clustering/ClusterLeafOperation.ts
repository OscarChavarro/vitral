import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";

export interface ClusterLeafOperation {
    apply(galerkinElement: GalerkinElement, galerkinState: GalerkinState, epsilon: number): void;
}
